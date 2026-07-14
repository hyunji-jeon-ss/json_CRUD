#include <iostream>
#include "Json.h"

int main() {
    using namespace json;

    // 문자열을 파싱하는 예제
    std::string text = R"({
        "name": "Hannah",
        "age": 29,
        "isStudent": false,
        "scores": [95, 88, 100],
        "address": { "city": "Seoul", "zip": "12345" }
    })";

    JsonValue value = JsonValue::parse(text);
    std::cout << "name: " << value["name"].asString() << std::endl;
    std::cout << "age: " << value["age"].asNumber() << std::endl;
    std::cout << "city: " << value["address"]["city"].asString() << std::endl;

    // 새로운 JSON 값 만들기
    JsonValue user = JsonValue::makeObject();
    user["id"] = 1;
    user["name"] = "Claude";
    user["active"] = true;
    user["tags"] = JsonValue::makeArray();
    user["tags"][0] = "cpp";
    user["tags"][1] = "json";

    // 파일로 저장하기
    user.saveToFile("user.json");

    // 파일에서 다시 읽어오기
    JsonValue loaded = JsonValue::parseFile("user.json");
    std::cout << "loaded id: " << loaded["id"].asNumber() << std::endl;
    std::cout << "loaded dump:\n" << loaded.dump(2) << std::endl;

    return 0;
}
