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
#include <cmath>

std::mutex mtx;
std::condition_variable cv;
bool done = false;
size_t ready_to_process = 0;
uint32_t chunk_size = 10000;

int write_to_binary(std::vector<int32_t>& data, std::string filename) {

    std::ofstream file(filename, std::ios::binary);
    if (file.is_open()) {
        uint64_t dsize = data.size();

        file.write(reinterpret_cast<char*>(&dsize), sizeof(dsize));

        if (!data.empty()) {
            file.write(reinterpret_cast<char*>(data.data()), dsize * sizeof(int32_t));
        }
        file.close();

    }
    
    return 0;
}

int read_binary_data(std::vector<int32_t>& data, std::string filename) {

    std::ifstream file(filename, std::ios::binary);

    if (file.is_open()) {
        uint64_t dsize = 0;

        file.read(reinterpret_cast<char*>(&dsize), sizeof(dsize));

        data.resize(dsize);
        if (dsize > 0) {
            file.read(reinterpret_cast<char*>(data.data()), dsize * sizeof(int32_t));
        }
        file.close();
    }

    return 0;
}

int read_txt_data(std::vector<int32_t>& data, std::string filename) {

    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Не удалось открыть файл\n";
        std::lock_guard<std::mutex> lock(mtx);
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
        

        if (count == chunk_size) {
            std::lock_guard<std::mutex> lock(mtx);
            cv.notify_one();
            count = 0;
        }
    }

    std::lock_guard<std::mutex> lock(mtx);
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
            data[index] *= static_cast<int32_t>(std::pow(std::abs(data[index]), 1.35) * std::cos(data[index]));
            // data[index] *= static_cast<int32_t>(std::sin(data[index]) * std::sqrt(std::abs(data[index])));
            index++;
        }
    }
}

void proccess_data_sequential(std::vector<int32_t>& data) {

    for (uint64_t i = 0; i < data.size(); i++) {
        data[i] *= static_cast<int32_t>(std::pow(std::abs(data[i]), 1.35) * std::cos(data[i]));
        // data[i] *= static_cast<int32_t>(std::sin(data[i]) * std::sqrt(std::abs(data[i])));;
    }
}

void proccess_data_from_txt_file(std::vector<int32_t>& data, std::string filename) {
    
    std::thread reader(read_txt_data, std::ref(data), filename);
    std::thread proccessor(proccess_data, std::ref(data));

    reader.join();
    proccessor.join();

    ready_to_process = 0;
    done = false;
}

void proccess_data_from_txt_file_sequential(std::vector<int32_t>& data, std::string filename) {
    
    read_txt_data(data, filename);
    proccess_data_sequential(data);

    ready_to_process = 0;
    done = false;
}

int main() {

    
    std::string filename = "random_data.txt";
    std::string filename_b = "binary_random_data.bin";
    std::vector<int32_t> file_data;
    std::vector<int32_t> file_data_b;
    // std::vector<int32_t> file_data_c;
    // std::vector<int32_t> file_data_d;

    // txt reading

    // auto start = std::chrono::steady_clock::now();
    // // read_txt_data(file_data, filename);
    // auto end = std::chrono::steady_clock::now();

    // auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    // auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    // std::cout << "Время работы: " << ms << " мс (" << us << " мкс)\n\n";
    
    // // binary reading

    // start = std::chrono::steady_clock::now();
    // read_binary_data(file_data_b, "binary_random_data.bin");
    // end = std::chrono::steady_clock::now();

    // ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    // us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    // std::cout << "Время работы: " << ms << " мс (" << us << " мкс)\n\n";

    // Sequential reading and processing from txt

    std::cout << "Sequential reading and processing from txt\n";

    auto start = std::chrono::steady_clock::now();
    proccess_data_from_txt_file_sequential(file_data, filename);
    auto end = std::chrono::steady_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Время работы: " << ms << " мс (" << us << " мкс)\n\n";

    // Parallel reading and processing from txt

    std::cout << "Parallel reading and processing from txt\n";

    start = std::chrono::steady_clock::now();
    proccess_data_from_txt_file(file_data_b, filename);
    end = std::chrono::steady_clock::now();

    ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Время работы: " << ms << " мс (" << us << " мкс)\n\n";

    /*
    

    proccess_data_from_txt_file(random_data, filename);
    
    std::cout << "Размер массива: " << random_data.size() << std::endl;

    int count = 0;
    for (int i = 0; i < 1000; i++) {
        std::cout << random_data[i] << " ";
        count++;

        if (count == 50) {
            std::cout << std::endl;
        }
    }

    */
   
    

    return 0;
}