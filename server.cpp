#include "httplib.h"
#include "car.h"
#include "hashtable.h"
#include "avl.h"
#include "trie.h"
#include "sort.h"
#include "stack.h"
#include "queue.h"
#include "sales.h"
#include "heap.h"
#include "deals.h"
#include "action.h"
#include "storage.h"
#include "benchmark.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Booking
{
    int id = 0;
    int carId = 0;
    string brand, model;
    int year = 0;
    string customer;
};

HashTable table;
AVLTree priceTree;
Trie nameTrie;
SalesList salesList;
Stack<Action> undoStack;
Stack<Action> redoStack;
Queue<Booking> bookingQueue;

int nextId = 1;
int nextSaleId = 1;
int nextBookingId = 1;
mutex mtx;
const string FILE_NAME = "cars.csv";
const string SALES_FILE = "sales.csv";
string jsonEscape(const string &s)
{
    string out;
    for (char ch : s)
    {
        if (ch == '"' || ch == '\\')
        {
            out += '\\';
            out += ch;
        }
        else if (ch == '\n' || ch == '\r')
            out += ' ';
        else
            out += ch;
    }
    return out;
}

string carToJson(const Car &c)
{
    return "{\"id\":" + to_string(c.id) +
           ",\"brand\":\"" + jsonEscape(c.brand) + "\"" +
           ",\"model\":\"" + jsonEscape(c.model) + "\"" +
           ",\"year\":" + to_string(c.year) +
           ",\"price\":" + to_string(c.price) +
           ",\"km\":" + to_string(c.km) +
           ",\"fuel\":\"" + jsonEscape(c.fuel) + "\"" +
           ",\"transmission\":\"" + jsonEscape(c.transmission) + "\"" +
           ",\"engineCC\":" + to_string(c.engineCC) +
           ",\"color\":\"" + jsonEscape(c.color) + "\"}";
}

string carsToJson(const vector<const Car *> &cars)
{
    string out = "[";
    for (size_t i = 0; i < cars.size(); i++)
    {
        if (i)
            out += ",";
        out += carToJson(*cars[i]);
    }
    return out + "]";
}

string saleToJson(const SaleRecord &s)
{
    return "{\"id\":" + to_string(s.id) +
           ",\"carId\":" + to_string(s.carId) +
           ",\"brand\":\"" + jsonEscape(s.brand) + "\"" +
           ",\"model\":\"" + jsonEscape(s.model) + "\"" +
           ",\"year\":" + to_string(s.year) +
           ",\"listPrice\":" + to_string(s.listPrice) +
           ",\"salePrice\":" + to_string(s.salePrice) +
           ",\"buyer\":\"" + jsonEscape(s.buyer) + "\"" +
           ",\"date\":\"" + jsonEscape(s.date) + "\"}";
}

string reply(bool ok, const string &msg)
{
    return string("{\"ok\":") + (ok ? "true" : "false") +
           ",\"msg\":\"" + jsonEscape(msg) + "\"" +
           ",\"total\":" + to_string(table.size()) +
           ",\"undoCount\":" + to_string(undoStack.size()) +
           ",\"redoCount\":" + to_string(redoStack.size()) +
           ",\"bookingCount\":" + to_string(bookingQueue.size()) + "}";
}

void sendJson(httplib::Response &res, const string &body)
{
    res.set_content(body, "application/json");
}

bool toInt(const string &s, int &out)
{
    try
    {
        size_t used = 0;
        out = stoi(s, &used);
        return used == s.size();
    }
    catch (...)
    {
        return false;
    }
}

bool toLL(const string &s, long long &out)
{
    try
    {
        size_t used = 0;
        out = stoll(s, &used);
        return used == s.size();
    }
    catch (...)
    {
        return false;
    }
}

int currentYear()
{
    time_t t = time(nullptr);
    tm *lt = localtime(&t);
    return lt ? lt->tm_year + 1900 : 2026;
}

string todayString()
{
    time_t t = time(nullptr);
    tm *lt = localtime(&t);
    if (!lt)
        return "unknown";
    char buf[16];
    strftime(buf, sizeof buf, "%Y-%m-%d", lt);
    return buf;
}

string carLabel(const Car &c)
{
    return c.brand + " " + c.model + " (ID " + to_string(c.id) + ")";
}

bool indexCar(const Car &c)
{
    if (!table.insert(c))
        return false;
    priceTree.insert(c.price, c.id);
    nameTrie.addCar(c.brand, c.model, c.id);
    return true;
}

bool unindexCar(int id, Car &removed)
{
    Car *p = table.find(id);
    if (!p)
        return false;
    removed = *p;
    table.remove(id);
    priceTree.remove(removed.price, id);
    nameTrie.removeCar(removed.brand, removed.model, id);
    return true;
}

void persist()
{
    saveCars(FILE_NAME, table);
    saveSales(SALES_FILE, salesList);
}

int compareText(const string &a, const string &b)
{
    size_t n = min(a.size(), b.size());
    for (size_t i = 0; i < n; i++)
    {
        int x = tolower(static_cast<unsigned char>(a[i]));
        int y = tolower(static_cast<unsigned char>(b[i]));
        if (x != y)
            return x < y ? -1 : 1;
    }
    if (a.size() == b.size())
        return 0;
    return a.size() < b.size() ? -1 : 1;
}

enum SortField
{
    F_ID,
    F_BRAND,
    F_MODEL,
    F_YEAR,
    F_PRICE,
    F_KM,
    F_ENGINE,
    F_FUEL,
    F_TRANSMISSION,
    F_COLOR,
    F_UNKNOWN
};

SortField fieldFromName(const string &n)
{
    if (n == "id")
        return F_ID;
    if (n == "brand")
        return F_BRAND;
    if (n == "model")
        return F_MODEL;
    if (n == "year")
        return F_YEAR;
    if (n == "price")
        return F_PRICE;
    if (n == "km")
        return F_KM;
    if (n == "engine")
        return F_ENGINE;
    if (n == "fuel")
        return F_FUEL;
    if (n == "transmission")
        return F_TRANSMISSION;
    if (n == "color")
        return F_COLOR;
    return F_UNKNOWN;
}

struct CarLess
{
    SortField field;
    bool ascending;

    static int cmp(long long a, long long b) { return (a > b) - (a < b); }

    int compare(const Car *a, const Car *b) const
    {
        switch (field)
        {
        case F_BRAND:
            return compareText(a->brand, b->brand);
        case F_MODEL:
            return compareText(a->model, b->model);
        case F_YEAR:
            return cmp(a->year, b->year);
        case F_PRICE:
            return cmp(a->price, b->price);
        case F_KM:
            return cmp(a->km, b->km);
        case F_ENGINE:
            return cmp(a->engineCC, b->engineCC);
        case F_FUEL:
            return compareText(a->fuel, b->fuel);
        case F_TRANSMISSION:
            return compareText(a->transmission, b->transmission);
        case F_COLOR:
            return compareText(a->color, b->color);
        default:
            return cmp(a->id, b->id);
        }
    }

    bool operator()(const Car *a, const Car *b) const
    {
        int c = compare(a, b);
        if (c == 0)
            return a->id < b->id;
        return ascending ? c < 0 : c > 0;
    }
};

bool applySort(const httplib::Request &req, vector<const Car *> &cars, string &err)
{
    string name = req.get_param_value("sort");
    if (name.empty())
        return true;
    SortField field = fieldFromName(name);
    if (field == F_UNKNOWN)
    {
        err = "Unknown sort field";
        return false;
    }
    CarLess less{field, req.get_param_value("dir") != "desc"};
    if (req.get_param_value("algo") == "quick")
        quickSort(cars, less);
    else
        mergeSort(cars, less);
    return true;
}

bool parseRange(const httplib::Request &req, long long &lo, long long &hi, string &err)
{
    lo = 0;
    hi = LLONG_MAX;
    string a = req.get_param_value("min");
    string b = req.get_param_value("max");
    if ((!a.empty() && !toLL(a, lo)) || (!b.empty() && !toLL(b, hi)))
    {
        err = "Min and max price must be numbers";
        return false;
    }
    if (lo > hi)
    {
        err = "Min price cannot be greater than max price";
        return false;
    }
    return true;
}

int main()
{
    int maxCarId = loadCars(FILE_NAME, table);
    int maxSoldCarId = 0;
    nextSaleId = loadSales(SALES_FILE, salesList, maxSoldCarId) + 1;
    nextId = max(maxCarId, maxSoldCarId) + 1;
    for (const Car *c : table.all())
    { // build the AVL tree and the trie
        priceTree.insert(c->price, c->id);
        nameTrie.addCar(c->brand, c->model, c->id);
    }

    httplib::Server svr;
    svr.set_mount_point("/", "./web");

    svr.Get("/api/status", [](const httplib::Request &, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        sendJson(res, reply(true, "")); });

    svr.Get("/api/cars", [](const httplib::Request &req, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        vector<const Car*> cars = table.all();
        if (req.get_param_value("sort").empty()) {
            mergeSort(cars, CarLess{F_ID, true});          
        } else {
            string err;
            if (!applySort(req, cars, err)) { sendJson(res, reply(false, err)); return; }
        }
        sendJson(res, carsToJson(cars)); });

    svr.Get("/api/range", [](const httplib::Request &req, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        long long lo, hi;
        string err;
        if (!parseRange(req, lo, hi, err)) { sendJson(res, reply(false, err)); return; }

        vector<const Car*> cars;
        for (int id : priceTree.rangeIds(lo, hi)) {        
            const Car* c = table.find(id);                 
            if (c) cars.push_back(c);
        }
        if (!applySort(req, cars, err)) { sendJson(res, reply(false, err)); return; }
        sendJson(res, carsToJson(cars)); });

    svr.Get("/api/search", [](const httplib::Request &req, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        long long lo, hi;
        string err;
        if (!parseRange(req, lo, hi, err)) { sendJson(res, reply(false, err)); return; }

        vector<const Car*> cars;
        for (int id : nameTrie.search(req.get_param_value("q"))) {
            const Car* c = table.find(id);
            if (c && c->price >= lo && c->price <= hi) cars.push_back(c);
        }
        if (!applySort(req, cars, err)) { sendJson(res, reply(false, err)); return; }
        sendJson(res, carsToJson(cars)); });

    svr.Post("/api/add", [](const httplib::Request &req, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        Car c;
        c.brand = sanitize(req.get_param_value("brand"));
        c.model = sanitize(req.get_param_value("model"));
        c.fuel = sanitize(req.get_param_value("fuel"));
        c.transmission = sanitize(req.get_param_value("transmission"));
        c.color = sanitize(req.get_param_value("color"));

        if (!toInt(req.get_param_value("year"), c.year) || !toLL(req.get_param_value("price"), c.price) ||
            !toInt(req.get_param_value("km"), c.km) || !toInt(req.get_param_value("engineCC"), c.engineCC)) {
            sendJson(res, reply(false, "Year, price, km and engine capacity must be numbers"));
            return;
        }
        if (c.brand.empty() || c.model.empty() || c.fuel.empty() || c.transmission.empty() || c.color.empty()) {
            sendJson(res, reply(false, "Please fill in all fields"));
            return;
        }
        if (c.year < 1980 || c.year > 2027 || c.price <= 0 || c.km < 0) {
            sendJson(res, reply(false, "Check year (1980-2027), price (> 0) and km (>= 0)"));
            return;
        }
        if (c.engineCC < 0 || c.engineCC > 8000) {
            sendJson(res, reply(false, "Engine capacity must be between 0 and 8000 cc (use 0 for electric)"));
            return;
        }

        c.id = nextId++;
        indexCar(c);
        Action a;
        a.type = ActionType::ADD;
        a.car = c;
        undoStack.push(a);
        redoStack.clear();                                 
        persist();
        sendJson(res, reply(true, "Car added with ID " + to_string(c.id))); });

    svr.Post("/api/delete", [](const httplib::Request &req, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        int id = 0;
        if (!toInt(req.get_param_value("id"), id)) { sendJson(res, reply(false, "Invalid car ID")); return; }

        Car removed;
        if (!unindexCar(id, removed)) { sendJson(res, reply(false, "No car with ID " + to_string(id))); return; }

        Action a;
        a.type = ActionType::DELETE_CAR;
        a.car = removed;
        undoStack.push(a);
        redoStack.clear();
        persist();
        sendJson(res, reply(true, "Car " + to_string(id) + " deleted")); });

    svr.Post("/api/sell", [](const httplib::Request &req, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        int id = 0;
        if (!toInt(req.get_param_value("id"), id)) { sendJson(res, reply(false, "Invalid car ID")); return; }
        string buyer = sanitize(req.get_param_value("buyer"));
        if (buyer.empty()) { sendJson(res, reply(false, "Please enter the buyer's name")); return; }

        const Car* existing = table.find(id);
        if (!existing) { sendJson(res, reply(false, "No car with ID " + to_string(id))); return; }

        long long salePrice = existing->price;             
        string p = req.get_param_value("price");
        if (!p.empty() && (!toLL(p, salePrice) || salePrice <= 0)) {
            sendJson(res, reply(false, "Sale price must be a positive number"));
            return;
        }

        Car sold;
        unindexCar(id, sold);
        SaleRecord s;
        s.id = nextSaleId++;
        s.carId = sold.id;
        s.brand = sold.brand;
        s.model = sold.model;
        s.year = sold.year;
        s.listPrice = sold.price;
        s.salePrice = salePrice;
        s.buyer = buyer;
        s.date = todayString();
        salesList.append(s);

        Action a;
        a.type = ActionType::SELL;
        a.car = sold;
        a.sale = s;
        undoStack.push(a);
        redoStack.clear();
        persist();
        sendJson(res, reply(true, "Sold " + carLabel(sold) + " to " + buyer)); });

    svr.Post("/api/undo", [](const httplib::Request &, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        Action a;
        if (!undoStack.pop(a)) { sendJson(res, reply(false, "Nothing to undo")); return; }

        Car tmp;
        string what;
        if (a.type == ActionType::ADD) {
            unindexCar(a.car.id, tmp);
            what = "adding " + carLabel(a.car);
        } else if (a.type == ActionType::DELETE_CAR) {
            indexCar(a.car);
            what = "deleting " + carLabel(a.car);
        } else {
            salesList.removeById(a.sale.id);
            indexCar(a.car);
            what = "selling " + carLabel(a.car);
        }
        redoStack.push(a);
        persist();
        sendJson(res, reply(true, "Undid " + what)); });

    svr.Post("/api/redo", [](const httplib::Request &, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        Action a;
        if (!redoStack.pop(a)) { sendJson(res, reply(false, "Nothing to redo")); return; }

        Car tmp;
        string what;
        if (a.type == ActionType::ADD) {
            indexCar(a.car);
            what = "adding " + carLabel(a.car);
        } else if (a.type == ActionType::DELETE_CAR) {
            unindexCar(a.car.id, tmp);
            what = "deleting " + carLabel(a.car);
        } else {
            unindexCar(a.car.id, tmp);
            salesList.append(a.sale);
            what = "selling " + carLabel(a.car);
        }
        undoStack.push(a);
        persist();
        sendJson(res, reply(true, "Redid " + what)); });

    svr.Get("/api/sales", [](const httplib::Request &, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        vector<SaleRecord> sales = salesList.toVector();   // oldest first

        long long revenue = 0;
        vector<pair<string, int>> perBrand;
        for (const SaleRecord& s : sales) {
            revenue += s.salePrice;
            bool found = false;
            for (auto& pb : perBrand)
                if (pb.first == s.brand) { pb.second++; found = true; break; }
            if (!found) perBrand.push_back({s.brand, 1});
        }
        string topBrand = "-";
        int topCount = 0;
        for (const auto& pb : perBrand)
            if (pb.second > topCount) { topBrand = pb.first; topCount = pb.second; }
        long long average = sales.empty() ? 0 : revenue / static_cast<long long>(sales.size());

        string out = "{\"report\":{\"count\":" + to_string(sales.size()) +
                     ",\"revenue\":" + to_string(revenue) +
                     ",\"average\":" + to_string(average) +
                     ",\"topBrand\":\"" + jsonEscape(topBrand) + "\"" +
                     ",\"topBrandCount\":" + to_string(topCount) + "},\"sales\":[";
        for (size_t i = sales.size(); i > 0; i--) {        // newest first
            out += saleToJson(sales[i - 1]);
            if (i > 1) out += ",";
        }
        out += "]}";
        sendJson(res, out); });

    svr.Get("/api/deals", [](const httplib::Request &req, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        int n = 5;
        toInt(req.get_param_value("n"), n);
        n = max(1, min(n, 20));

        int year = currentYear();
        vector<DealEntry> entries;
        for (const Car* c : table.all()) {
            DealEntry e;
            e.score = dealScore(*c, year);
            e.id = c->id;
            entries.push_back(e);
        }
        MinHeap<DealEntry> heap;
        heap.build(entries);                               

        string out = "[";
        bool first = true;
        DealEntry e;
        for (int k = 0; k < n && heap.pop(e); k++) {       
            const Car* c = table.find(e.id);
            if (!c) continue;
            string j = carToJson(*c);
            j.pop_back();                                  
            j += ",\"score\":" + to_string(static_cast<long long>(e.score)) + "}";
            if (!first) out += ",";
            first = false;
            out += j;
        }
        out += "]";
        sendJson(res, out); });

    svr.Post("/api/book", [](const httplib::Request &req, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        int id = 0;
        if (!toInt(req.get_param_value("id"), id)) { sendJson(res, reply(false, "Invalid car ID")); return; }
        string name = sanitize(req.get_param_value("name"));
        if (name.empty()) { sendJson(res, reply(false, "Please enter the customer's name")); return; }

        const Car* c = table.find(id);
        if (!c) { sendJson(res, reply(false, "No car with ID " + to_string(id))); return; }

        Booking b;
        b.id = nextBookingId++;
        b.carId = c->id;
        b.brand = c->brand;
        b.model = c->model;
        b.year = c->year;
        b.customer = name;
        bookingQueue.enqueue(b);
        sendJson(res, reply(true, "Test drive booked for " + name + ". Place in line: " + to_string(bookingQueue.size()))); });

    svr.Post("/api/booking/next", [](const httplib::Request &, httplib::Response &res)
             {
        lock_guard<mutex> lock(mtx);
        Booking b;
        if (!bookingQueue.dequeue(b)) { sendJson(res, reply(false, "Nobody is waiting for a test drive")); return; }
        sendJson(res, reply(true, "Test drive for " + b.customer + " (" + b.brand + " " + b.model + ") is done")); });

    svr.Get("/api/bookings", [](const httplib::Request &, httplib::Response &res)
            {
        lock_guard<mutex> lock(mtx);
        vector<Booking> line = bookingQueue.toVector();    
        string out = "[";
        for (size_t i = 0; i < line.size(); i++) {
            const Booking& b = line[i];
            if (i) out += ",";
            out += "{\"id\":" + to_string(b.id) + ",\"pos\":" + to_string(i + 1) +
                   ",\"customer\":\"" + jsonEscape(b.customer) + "\"" +
                   ",\"carId\":" + to_string(b.carId) +
                   ",\"brand\":\"" + jsonEscape(b.brand) + "\"" +
                   ",\"model\":\"" + jsonEscape(b.model) + "\"" +
                   ",\"year\":" + to_string(b.year) +
                   ",\"available\":" + (table.find(b.carId) ? "true" : "false") + "}";
        }
        out += "]";
        sendJson(res, out); });

    svr.Get("/api/benchmark", [](const httplib::Request &req, httplib::Response &res)
            {
        int n = 5000;
        toInt(req.get_param_value("n"), n);
        n = max(100, min(n, 20000));
        sendJson(res, runBenchmark(n)); });

    system("start http://localhost:8080");
    svr.listen("localhost", 8080);
    return 0;
}
