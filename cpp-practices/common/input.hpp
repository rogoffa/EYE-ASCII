#pragma once

#include <charconv>
#include <cctype>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <limits>
#include <type_traits>

template <std::size_t N>
bool readLine(const char* prompt, char (&buffer)[N]) {
    while (true) {
        std::cout << prompt;
        if (!std::cin.getline(buffer, N)) {
            if (std::cin.eof() || std::cin.bad()) {
                return false;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Слишком длинная строка. Повторите ввод.\n";
            continue;
        }

        const auto length = std::cin.gcount() - (std::cin.eof() ? 0 : 1);
        if (std::memchr(buffer, '\0', static_cast<std::size_t>(length))) {
            std::cout << "Недопустимый символ. Повторите ввод.\n";
            continue;
        }

        char* first = buffer;
        char* last = buffer + length;
        while (first < last && std::isspace(static_cast<unsigned char>(*first))) {
            ++first;
        }
        while (last > first && std::isspace(static_cast<unsigned char>(last[-1]))) {
            --last;
        }
        std::memmove(buffer, first, static_cast<std::size_t>(last - first));
        buffer[last - first] = '\0';
        return true;
    }
}

template <typename T>
bool readNumber(const char* prompt, T& result) {
    char buffer[128]{};
    while (readLine(prompt, buffer)) {
        const char* first = buffer;
        const char* last = buffer + std::strlen(buffer);
        if (*first == '+' && (std::isdigit(static_cast<unsigned char>(first[1]))
            || (std::is_floating_point_v<T> && first[1] == '.'))) {
            ++first;
        }
        T value{};
        const auto parsed = std::from_chars(first, last, value);
        if (parsed.ec == std::errc{} && parsed.ptr == last) {
            result = value;
            return true;
        }
        std::cout << "Некорректное число. Повторите ввод.\n";
    }
    return false;
}
