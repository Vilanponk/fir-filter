#include <iostream> 
#include <thread>
#include <mutex>
#include <fstream>
#include <vector>
#include <string>
#include <condition_variable>
#include <functional>
#include <filesystem>
#include <chrono>

std::mutex mtx;
std::condition_variable cv;
bool done = false;
size_t ready_to_process = 0;
uint32_t chunk_size = 10000;

int read_data(std::vector<int32_t>& data, std::string filename) {

    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Не удалось открыть файл\n";
        std::unique_lock<std::mutex> lock(mtx);
        cv.notify_one();
        return 1;
    }
    
    std::streamsize ssize = std::filesystem::file_size(filename);
    size_t els = ssize / sizeof(int32_t) + 1;
    data.reserve(els);

    int32_t value;
    int count = 0;

    while (file >> value) {
        data.push_back(value);
        count++;
        ready_to_process++;
       // std::cout << chunk_size << " ";

        if (count == chunk_size) {
            std::unique_lock<std::mutex> lock(mtx);
            cv.notify_one();
            count = 0;
        }
    }

    std::unique_lock<std::mutex> lock(mtx);
    done = true;
    cv.notify_one();

    return 0;
}

void proccess_data(std::vector<int32_t>& data) {

    size_t index = 0;
    
    while (true) {
        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [index] { return ready_to_process > index || done; });

            if (ready_to_process == index && done) {
                break;
            }
        }

        while (ready_to_process > index) {
            data[index] *= -1;
            index++;
        }
    }
}

void proccess_data_from_file(std::vector<int32_t>& data, std::string filename) {
    
    std::thread reader(read_data, std::ref(data), filename);
    std::thread proccessor(proccess_data, std::ref(data));

    reader.join();
    proccessor.join();
}

int main() {

    std::string filename = "random_data.txt";
    std::vector<int32_t> random_data;

    auto start = std::chrono::steady_clock::now();

    proccess_data_from_file(random_data, filename);
    
    auto end = std::chrono::steady_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Время работы: " << ms << " мс (" << us << " мкс)\n";
    std::cout << "Размер массива: " << random_data.size() << std::endl;

    int count = 0;
    for (int i = 0; i < 1000; i++) {
        std::cout << random_data[i] << " ";
        count++;

        if (count == 50) {
            std::cout << std::endl;
        }
    }
    return 0;
}