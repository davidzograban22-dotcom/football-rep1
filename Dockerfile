FROM gcc:latest
WORKDIR /app
COPY main.cpp .
RUN git clone --depth 1 https://github.com && cp cpp-httplib/httplib.h . && rm -rf cpp-httplib
RUN g++ -std=c++17 main.cpp -o server -lpthread
EXPOSE 8080
CMD ["./server"]
