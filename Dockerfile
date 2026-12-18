FROM gcc:latest
WORKDIR /app
COPY main.cpp .
RUN H="github.com" && git clone --depth 1 "https://${H}/yhirose/cpp-httplib.git" && cp cpp-httplib/httplib.h . && rm -rf cpp-httplib
RUN g++ -std=c++17 main.cpp -o server -lpthread
EXPOSE 8080
CMD ["./server"]
