FROM gcc:latest
WORKDIR /app
COPY main.cpp .
RUN wget -O httplib.h https://githubusercontent.com
RUN g++ -std=c++17 main.cpp -o server -lpthread
EXPOSE 8080
CMD ["./server"]
