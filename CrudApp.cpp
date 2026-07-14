#include <iostream>
#include <string>
#include <limits>
#ifdef _WIN32
#include <windows.h>
#endif
#include "Json.h"

using namespace json;

static const std::string DATA_FILE = "data.json";

// data.json이 없으면 빈 배열로 새로 만들어 반환
JsonValue loadData() {
    try {
        return JsonValue::parseFile(DATA_FILE);
    } catch (const std::exception&) {
        return JsonValue::makeArray();
    }
}

void saveData(const JsonValue& data) {
    data.saveToFile(DATA_FILE, 4);
}

int nextId(const JsonValue& data) {
    int maxId = 0;
    for (const auto& item : data.asArray()) {
        int id = static_cast<int>(item["id"].asNumber());
        if (id > maxId) maxId = id;
    }
    return maxId + 1;
}

// 배열에서 id로 인덱스를 찾음. 없으면 -1
int findIndexById(const JsonValue& data, int id) {
    const auto& arr = data.asArray();
    for (size_t i = 0; i < arr.size(); ++i) {
        if (static_cast<int>(arr[i]["id"].asNumber()) == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int readInt(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        try {
            return std::stoi(line);
        } catch (const std::exception&) {
            std::cout << "숫자를 입력해주세요.\n";
        }
    }
}

void printRecord(const JsonValue& item) {
    std::cout << "ID: " << static_cast<int>(item["id"].asNumber())
               << " | 이름: " << item["name"].asString()
               << " | 전화번호: " << item["phone"].asString()
               << " | 이메일: " << item["email"].asString() << "\n";
}

void createRecord() {
    JsonValue data = loadData();

    JsonValue item = JsonValue::makeObject();
    item["id"] = nextId(data);
    item["name"] = readLine("이름: ");
    item["phone"] = readLine("전화번호: ");
    item["email"] = readLine("이메일: ");

    data.asArray().push_back(item);
    saveData(data);

    std::cout << "저장되었습니다. (ID: " << static_cast<int>(item["id"].asNumber()) << ")\n";
}

void readAll() {
    JsonValue data = loadData();
    const auto& arr = data.asArray();

    if (arr.empty()) {
        std::cout << "저장된 데이터가 없습니다.\n";
        return;
    }

    std::cout << "총 " << arr.size() << "건\n";
    for (const auto& item : arr) {
        printRecord(item);
    }
}

void readById() {
    JsonValue data = loadData();
    int id = readInt("조회할 ID: ");

    int idx = findIndexById(data, id);
    if (idx < 0) {
        std::cout << "해당 ID의 데이터를 찾을 수 없습니다.\n";
        return;
    }

    printRecord(data.asArray()[idx]);
}

void updateRecord() {
    JsonValue data = loadData();
    int id = readInt("수정할 ID: ");

    int idx = findIndexById(data, id);
    if (idx < 0) {
        std::cout << "해당 ID의 데이터를 찾을 수 없습니다.\n";
        return;
    }

    JsonValue& item = data.asArray()[idx];
    std::cout << "현재 데이터 -> ";
    printRecord(item);

    std::cout << "수정할 필드를 선택하세요 (1: 이름, 2: 전화번호, 3: 이메일): ";
    std::string choice;
    std::getline(std::cin, choice);

    if (choice == "1") {
        item["name"] = readLine("새 이름: ");
    } else if (choice == "2") {
        item["phone"] = readLine("새 전화번호: ");
    } else if (choice == "3") {
        item["email"] = readLine("새 이메일: ");
    } else {
        std::cout << "잘못된 선택입니다. 수정이 취소되었습니다.\n";
        return;
    }

    saveData(data);
    std::cout << "수정되었습니다.\n";
}

void deleteRecord() {
    JsonValue data = loadData();
    int id = readInt("삭제할 ID: ");

    int idx = findIndexById(data, id);
    if (idx < 0) {
        std::cout << "해당 ID의 데이터를 찾을 수 없습니다.\n";
        return;
    }

    auto& arr = data.asArray();
    std::cout << "다음 데이터를 삭제합니다 -> ";
    printRecord(arr[idx]);

    std::string confirm = readLine("정말 삭제하시겠습니까? (y/n): ");
    if (confirm != "y" && confirm != "Y") {
        std::cout << "삭제가 취소되었습니다.\n";
        return;
    }

    arr.erase(arr.begin() + idx);
    saveData(data);
    std::cout << "삭제되었습니다.\n";
}

void printMenu() {
    std::cout << "\n===== 회원 관리 CRUD =====\n"
               << "1. Create - 새 데이터 등록\n"
               << "2. Read   - 전체 목록 보기\n"
               << "3. Read   - ID로 검색\n"
               << "4. Update - 데이터 수정\n"
               << "5. Delete - 데이터 삭제\n"
               << "0. 종료\n"
               << "선택: ";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    while (true) {
        printMenu();
        std::string choice;
        std::getline(std::cin, choice);

        if (choice == "1") createRecord();
        else if (choice == "2") readAll();
        else if (choice == "3") readById();
        else if (choice == "4") updateRecord();
        else if (choice == "5") deleteRecord();
        else if (choice == "0") {
            std::cout << "프로그램을 종료합니다.\n";
            break;
        } else {
            std::cout << "잘못된 입력입니다. 다시 선택해주세요.\n";
        }
    }

    return 0;
}
