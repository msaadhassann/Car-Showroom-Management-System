CAR SHOWROOM MANAGEMENT SYSTEM - how to run
===========================================

Folder layout (inside your Desktop\showroom folder):

  showroom\
    httplib.h        <- you already have this (not in this zip, do not delete it)
    cars.csv         <- you already have this (not in this zip, your data stays safe)
    server.cpp  car.h  hashtable.h  avl.h  trie.h  sort.h  stack.h
    queue.h  sales.h  heap.h  deals.h  action.h  storage.h  benchmark.h
    web\
      index.html

Compile (open cmd inside the showroom folder):

  g++ server.cpp -o server -std=c++17 -lws2_32 -lwsock32 -D_WIN32_WINNT=0x0A00

Run:

  server

The browser opens at http://localhost:8080
Stop the server with Ctrl+C in the black window (do this before compiling again).
