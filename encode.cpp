#include <algorithm>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <utility>
#include <vector>
#include <unordered_map>
#include <queue>
#include <filesystem>
#include <cmath>




using std::cout;

// Initial idea:
// Keep track of total number of symbols (including repeats)
// Parse file, adding symbols to a hashmap of symbol: frequency
// Estimate probability with (frequency / total) symbols
// Create a binary tree by combining symbols with lowest probabilities until we reach the root node
// Output encoded version of file with only 1's and 0's



struct CompareFrequencies {
    bool operator() (const std::pair<std::string, int> symb1, const std::pair<std::string, int> symb2) {
        // Create Min-heap
        return symb1.second > symb2.second;
    }
};

struct Code {
    int code_size; // actual number of bits in code
    std::bitset<8> bits;
};

int stob(const std::string& s) {
    // take in string containing binary and convert to integer
    return stoi(s, nullptr, 2);
}

// int total_bits(const std::unordered_map<char, int>& codes) {
//     int total = 0;
//     for (const auto& code : codes) {
//         total += code.second;
//     }
//
//     return std::ceil(std::sqrt(total));
// }

int bits_from_int(int num) {
    return std::ceil(std::sqrt(num));
}

std::unordered_map<char, int> find_frequencies(std::ifstream &inFile) {
    char curr_char;
    std::unordered_map<char, int> freqs;
    while (inFile >> curr_char) {
        freqs[curr_char] += 1;
    }
    return freqs;
}


std::vector<std::string> combine_symbols(std::priority_queue<std::pair<std::string, int>, std::vector<std::pair<std::string, int>>, CompareFrequencies> &symb_freq) {
    std::vector<std::string> symbols;

    // traverse the priority queue
    // combine two lowest frequency, add to symbol vector, add new symbol to 
    // priority queue with new frequency
    if (symb_freq.size() == 1) {
        symbols.push_back(symb_freq.top().first);
    }
    while (symb_freq.size() > 1) {
        // need at least two symbols left in priority queue to combine
        // get the two symbols
        std::pair<std::string, int> symb1 = symb_freq.top();
        symb_freq.pop();
        std::pair<std::string, int> symb2 = symb_freq.top();
        symb_freq.pop();
        // combine the symbols
        std::pair<std::string, int> combinedSymb;
        combinedSymb.first = symb1.first + symb2.first;
        combinedSymb.second = symb1.second + symb2.second;
        // add the symbols we combined to the symbol vector
        symbols.push_back(symb2.first);
        symbols.push_back(symb1.first);
        // add back into the priority queue
        symb_freq.push(combinedSymb);
        std::cout << "=";
    }
    return symbols;
}

std::unordered_map<char, Code> get_code_dict(const std::vector<std::string> &symbols) {
    std::unordered_map<char, Code> code_dict;
    int path = 0;
    bool foundLetter = false; // if we find two letters in a row, then the end of the first symbol should be 
    // 0 and the second 1 
    // traverse symbol vector backwards to start with most frequent symbols
    for (int i = symbols.size() - 1; i >= 0; --i) {
        if (symbols.at(i).size() > 1) {
            // this means we have reached the end of one of the branches
            // make sure the end of the path is 0 and add to symbol dictionary
            path = (path << 1) | 1; 
            foundLetter = false;
        }
        else if ((symbols.at(i).size() == 1) && (!foundLetter)) {
            path = (path << 1);
            code_dict[symbols.at(i).at(0)] = {bits_from_int(path), std::bitset<8>(path)};
            foundLetter = true;
        }
        else if ((symbols.at(i).size() == 1) && (foundLetter)) {
            if (path % 2 == 0) {
                path = path | 1;
            }
            else {
                path = (path << 1);
            }
            code_dict[symbols.at(i).at(0)] = {bits_from_int(path), std::bitset<8>(path)};
            foundLetter = true;
            // need to check if end of path is 0 or one before we commit to this
        }
        std::cout << "Symbol: " << symbols.at(i) << " Path: " << path << '\n';
        std::cout << "=";
    }

    return code_dict;
}


void encode(std::unordered_map<char, int> &freqs, std::ifstream &inFile, 
            std::ofstream &outFile, const std::filesystem::path& outPath) {
    std::unordered_map<char, Code> symbol_dict;
    std::priority_queue<std::pair<std::string, int>, std::vector<std::pair<std::string, int>>, CompareFrequencies> symbolFreq;
    std::vector<std::string> symbols;
    // populate the priority queue
    for (const auto freq : freqs) {
        std::pair<std::string, int> symb_freq;
        symb_freq.first = std::string() + freq.first;
        symb_freq.second = freq.second;
        symbolFreq.push(symb_freq);
        std::cout << "=";
    } 

    // get vector with symbols
    symbols = combine_symbols(symbolFreq);

    // traverse vector with symbols to get the dictionary
    symbol_dict = get_code_dict(symbols);

    // write encoded version to file
    for (const auto symb : symbol_dict) {
        outFile << symb.first << ' ' << symb.second.bits << ' ';
        std::cout << "=";
    }
    char current_char; 
    inFile.clear();
    inFile.seekg(0, std::ios::beg);
    // int num_bits = total_bits(symbol_dict); 
    // std::vector<int> bits(num_bits);
    int current_bits = 0;
    // loop through each character, 
    // add the bits to a string
    // if not size 8, then move to next character
    // continue adding bits until reaching size 8
    // print to file
    // repeat until reaching the end of the file
    std::bitset<8> current_byte;
    std::bitset<8> current_code;
    int current_byte_idx = 0;
    bool dirty = false;
    while (inFile >> current_char) {
        current_code = symbol_dict[current_char].bits;
        int current_size = symbol_dict[current_char].code_size;
        for (int i = 0; i < current_size; ++i) {
            if (current_byte_idx == 8) {
                std::cout << "ENTERED HERE\n";
                current_byte_idx = 0;
                std::bitset<8> output_bits;
                for (int j = 0; j < 8; ++j) {
                    output_bits[7 - j] = current_byte[j];
                }
                uint8_t output_byte = static_cast<uint8_t>(output_bits.to_ulong());
                outFile.write(reinterpret_cast<const char*>(&output_byte), 1);
                dirty = false;
            }
            current_byte[current_byte_idx] = current_code[i];
            current_byte_idx++;
            dirty = true;
        }
    }
    if (dirty) {
        std::bitset<8> output_bits;
        for (int j = 0; j < current_byte_idx; ++j) {
            output_bits[current_byte_idx - 1 - j] = current_byte[j];
        }
        uint8_t output_byte = static_cast<uint8_t>(output_bits.to_ulong());
        outFile.write(reinterpret_cast<const char*>(&output_byte), 1);  
    }
    outFile.flush();

    std::cout << "\nFinished encoding file!\n";
    std::cout << "New file size: ";
    try {
        std::uintmax_t file_size = std::filesystem::file_size(outPath);
        std::cout << file_size << " bytes\n";
    }
    catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }

    std::cout << "Find the compressed file at " << outPath << '\n';
}


int main(int argc, char* argv[]) {
    // arguments: executable, encode/decode (e or d), file to encode/decode

    if (argc < 3) {
        cout << "Error: expected more command line arguments.\n";
        std::exit(1);
    }

    std::string inFileName = argv[2];
    std::ifstream inFile(inFileName);

    std::string outFileName;

    if (*argv[1] == 'e') {
        // option = "encode";
        for (size_t i = 0; i < inFileName.size(); ++i) {
            if (inFileName.at(i) == '.') {
                break;
            }
            outFileName += inFileName.at(i);
        }
        outFileName = outFileName + "_encoded.bin";
        std::ofstream outFile(outFileName, std::ios::binary);
        std::filesystem::path inFilePath = inFileName;
        std::filesystem::path outFilePath = outFileName;
        std::cout << "Encoding " << inFileName << " by creating a Huffman coding of the file.\n";
        std::cout << "Original file size: ";
        try {
            std::uintmax_t originalFileSize = std::filesystem::file_size(inFilePath);
            std::cout << originalFileSize << " bytes\n";
        }
        catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << '\n';
        }
        std::cout << "Encoding...\n";
        std::unordered_map<char, int> frequencies = find_frequencies(inFile);
        encode(frequencies, inFile, outFile, outFilePath);
        
    }
    else {
        // option = "decode";   
        outFileName = inFileName + "_decoded";
    }
}
