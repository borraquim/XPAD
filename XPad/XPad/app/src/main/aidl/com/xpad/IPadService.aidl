package com.xpad;
interface IPadService {
    void destroy() = 16777114;
    String start(String bin) = 1;
    void stop() = 2;
}
