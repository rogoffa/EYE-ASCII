#include "../common/input.hpp"

class AssociativeArray {
public:
    static constexpr std::size_t capacity = 20;
    static constexpr std::size_t keyCapacity = 64;

    enum class InsertResult { inserted, duplicate, full, invalidKey };

    InsertResult insert(const char* key, int value) {
        if (!validKey(key)) {
            return InsertResult::invalidKey;
        }
        if (findIndex(key) != count_) {
            return InsertResult::duplicate;
        }
        if (full()) {
            return InsertResult::full;
        }
        std::strcpy(entries_[count_].key, key);
        entries_[count_].value = value;
        ++count_;
        return InsertResult::inserted;
    }

    bool update(const char* key, int value) {
        const auto index = findIndex(key);
        if (index == count_) {
            return false;
        }
        entries_[index].value = value;
        return true;
    }

    bool erase(const char* key) {
        const auto index = findIndex(key);
        if (index == count_) {
            return false;
        }

        for (auto next = index + 1; next < count_; ++next) {
            entries_[next - 1] = entries_[next];
        }
        entries_[--count_] = Entry{};
        return true;
    }

    bool find(const char* key, int& value) const {
        const auto index = findIndex(key);
        if (index == count_) {
            return false;
        }
        value = entries_[index].value;
        return true;
    }

    std::size_t size() const {
        return count_;
    }

    bool empty() const {
        return count_ == 0;
    }

    bool full() const {
        return count_ == capacity;
    }

    void clear() {
        while (!empty()) {
            entries_[--count_] = Entry{};
        }
    }

    void print() const {
        std::cout << "Записей: " << size() << '/' << capacity << '\n';
        if (empty()) {
            std::cout << "Массив пуст.\n";
        }
        for (std::size_t index = 0; index < count_; ++index) {
            std::cout << entries_[index].key << " = " << entries_[index].value << '\n';
        }
    }

    bool validate() const {
        if (count_ > capacity) {
            return false;
        }
        for (std::size_t index = 0; index < count_; ++index) {
            const auto& key = entries_[index].key;
            if (key[0] == '\0' || std::memchr(key, '\0', keyCapacity) == nullptr) {
                return false;
            }
            for (std::size_t previous = 0; previous < index; ++previous) {
                if (std::strcmp(entries_[previous].key, key) == 0) {
                    return false;
                }
            }
        }
        for (auto index = count_; index < capacity; ++index) {
            if (entries_[index].key[0] != '\0' || entries_[index].value != 0) {
                return false;
            }
        }
        return true;
    }

private:
    struct Entry {
        char key[keyCapacity]{};
        int value{};
    };

    Entry entries_[capacity]{};
    std::size_t count_{};

    static bool validKey(const char* key) {
        return key != nullptr && key[0] != '\0' && std::strlen(key) < keyCapacity;
    }

    std::size_t findIndex(const char* key) const {
        if (validKey(key)) {
            for (std::size_t index = 0; index < count_; ++index) {
                if (std::strcmp(entries_[index].key, key) == 0) {
                    return index;
                }
            }
        }
        return count_;
    }
};

using Key = char[AssociativeArray::keyCapacity];

bool readKey(Key& key) {
    while (readLine("Ключ: ", key)) {
        if (key[0] != '\0') {
            return true;
        }
        std::cout << "Ключ не может быть пустым.\n";
    }
    return false;
}

void printStatus(const AssociativeArray& entries) {
    entries.print();
    std::cout << std::boolalpha << "empty(): " << entries.empty()
              << ", full(): " << entries.full()
              << ", validate(): " << entries.validate() << '\n';
}

void printInsertResult(AssociativeArray::InsertResult result) {
    using Result = AssociativeArray::InsertResult;
    switch (result) {
        case Result::inserted: std::cout << "Запись добавлена.\n"; break;
        case Result::duplicate: std::cout << "Такой ключ уже существует.\n"; break;
        case Result::full: std::cout << "Массив заполнен.\n"; break;
        case Result::invalidKey: std::cout << "Недопустимый ключ.\n"; break;
    }
}

int main() {
    AssociativeArray entries;
    while (true) {
        std::cout << "\n1. Добавить  2. Изменить  3. Удалить  4. Найти\n"
                     "5. Содержимое и состояние  6. Очистить  0. Выйти\n";
        int command{};
        if (!readNumber("Команда: ", command) || command == 0) {
            break;
        }
        if (command == 5) {
            printStatus(entries);
            continue;
        }
        if (command == 6) {
            entries.clear();
            printStatus(entries);
            continue;
        }
        if (command < 1 || command > 4) {
            std::cout << "Нет такой команды.\n";
            continue;
        }

        Key key{};
        if (!readKey(key)) {
            break;
        }
        int value{};
        if ((command == 1 || command == 2) && !readNumber("Целое значение: ", value)) {
            break;
        }
        switch (command) {
            case 1: printInsertResult(entries.insert(key, value)); break;
            case 2:
                std::cout << (entries.update(key, value) ? "Значение изменено.\n" : "Ключ не найден.\n");
                break;
            case 3:
                if (entries.empty()) {
                    std::cout << "Массив пуст. Нечего удалять.\n";
                } else {
                    std::cout << (entries.erase(key) ? "Запись удалена.\n" : "Ключ не найден.\n");
                }
                break;
            case 4:
                if (entries.find(key, value)) {
                    std::cout << key << " = " << value << '\n';
                } else {
                    std::cout << "Ключ не найден.\n";
                }
                continue;
        }
        printStatus(entries);
    }
}
