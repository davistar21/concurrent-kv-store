//#include <iostream>
//#include <optional>
//#include <string>
//#include <utility>
//#include <unordered_map>
//
//using namespace std;
//
//int main() {
//    // Lesson 01: compile this smoke test, then try std::nullopt.
//    // Lesson 03: replace it with your store demonstration.
//    //optional<std::string> value = nullopt;
//    //cout << value.value_or("missing") << '\n';
//
//    std::string original = "first";
//    std::string copy = original;
//    const std::string& borrowed = original;
//    original = "second";
//    //string moved = move(original);
//
//    cout << copy << original << borrowed << endl;
//    unordered_map<string, string> data;
//    data.insert_or_assign("name", "ada");
//    data["role"] = "admin";
//    auto mapPrint = [&] {
//        for (auto& [a, b] : data) {
//            cout << a << " " << b << endl;
//        }
//        };
//    data["city"] = "london";
//    data["city"] = "paris";
//    mapPrint();
//    auto it = data.find("name"); // it is always a pointer
//    if (it != data.end()) {
//        cout << it->first << " " << it->second << endl;
//    }
//    cout << data.size() << endl;;
//    data.find("class");
//    cout << data.size() << endl;
//    cout << data["class"] << endl;
//    cout << data.size() << endl;
//    mapPrint();
//    cout << data.erase("class") << "\n";
//    cout << data.erase("class") << endl;
//    mapPrint();
//}
