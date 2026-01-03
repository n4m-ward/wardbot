/*
 * Simple JSON implementation for script storage
 * Minimal implementation for this project's needs
 */

#ifndef SIMPLE_JSON_HPP
#define SIMPLE_JSON_HPP

#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <fstream>

namespace json {

class Value;
typedef std::map<std::string, Value> Object;
typedef std::vector<Value> Array;

class Value {
public:
    enum Type { Null, Bool, Number, String, ArrayType, ObjectType };
    
    Value() : type_(Null), boolVal_(false), numVal_(0) {}
    Value(bool b) : type_(Bool), boolVal_(b), numVal_(0) {}
    Value(int n) : type_(Number), boolVal_(false), numVal_(static_cast<double>(n)) {}
    Value(double n) : type_(Number), boolVal_(false), numVal_(n) {}
    Value(const std::string& s) : type_(String), boolVal_(false), numVal_(0), strVal_(s) {}
    Value(const char* s) : type_(String), boolVal_(false), numVal_(0), strVal_(s) {}
    Value(const Array& a) : type_(ArrayType), boolVal_(false), numVal_(0), arrVal_(a) {}
    Value(const Object& o) : type_(ObjectType), boolVal_(false), numVal_(0), objVal_(o) {}
    
    Type getType() const { return type_; }
    bool isNull() const { return type_ == Null; }
    bool isBool() const { return type_ == Bool; }
    bool isNumber() const { return type_ == Number; }
    bool isString() const { return type_ == String; }
    bool isArray() const { return type_ == ArrayType; }
    bool isObject() const { return type_ == ObjectType; }
    
    bool asBool() const { return boolVal_; }
    int asInt() const { return static_cast<int>(numVal_); }
    double asDouble() const { return numVal_; }
    const std::string& asString() const { return strVal_; }
    Array& asArray() { return arrVal_; }
    const Array& asArray() const { return arrVal_; }
    Object& asObject() { return objVal_; }
    const Object& asObject() const { return objVal_; }
    
    Value& operator[](const std::string& key) {
        if (type_ != ObjectType) {
            type_ = ObjectType;
            objVal_.clear();
        }
        return objVal_[key];
    }
    
    Value& operator[](size_t index) {
        if (type_ != ArrayType) {
            type_ = ArrayType;
            arrVal_.clear();
        }
        if (index >= arrVal_.size()) {
            arrVal_.resize(index + 1);
        }
        return arrVal_[index];
    }
    
    void push_back(const Value& v) {
        if (type_ != ArrayType) {
            type_ = ArrayType;
            arrVal_.clear();
        }
        arrVal_.push_back(v);
    }
    
    size_t size() const {
        if (type_ == ArrayType) return arrVal_.size();
        if (type_ == ObjectType) return objVal_.size();
        return 0;
    }
    
    bool contains(const std::string& key) const {
        if (type_ != ObjectType) return false;
        return objVal_.find(key) != objVal_.end();
    }
    
    std::string serialize() const {
        std::ostringstream oss;
        serializeImpl(oss);
        return oss.str();
    }
    
    static Value parse(const std::string& str) {
        size_t pos = 0;
        return parseImpl(str, pos);
    }
    
private:
    Type type_;
    bool boolVal_;
    double numVal_;
    std::string strVal_;
    Array arrVal_;
    Object objVal_;
    
    void serializeImpl(std::ostringstream& oss) const {
        switch (type_) {
            case Null:
                oss << "null";
                break;
            case Bool:
                oss << (boolVal_ ? "true" : "false");
                break;
            case Number:
                oss << numVal_;
                break;
            case String:
                oss << "\"" << escapeString(strVal_) << "\"";
                break;
            case ArrayType:
                oss << "[";
                for (size_t i = 0; i < arrVal_.size(); ++i) {
                    if (i > 0) oss << ",";
                    arrVal_[i].serializeImpl(oss);
                }
                oss << "]";
                break;
            case ObjectType:
                oss << "{";
                bool first = true;
                for (const auto& kv : objVal_) {
                    if (!first) oss << ",";
                    first = false;
                    oss << "\"" << escapeString(kv.first) << "\":";
                    kv.second.serializeImpl(oss);
                }
                oss << "}";
                break;
        }
    }
    
    static std::string escapeString(const std::string& s) {
        std::string result;
        for (char c : s) {
            switch (c) {
                case '"': result += "\\\""; break;
                case '\\': result += "\\\\"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                case '\t': result += "\\t"; break;
                default: result += c; break;
            }
        }
        return result;
    }
    
    static std::string unescapeString(const std::string& s) {
        std::string result;
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '\\' && i + 1 < s.size()) {
                switch (s[i + 1]) {
                    case '"': result += '"'; ++i; break;
                    case '\\': result += '\\'; ++i; break;
                    case 'n': result += '\n'; ++i; break;
                    case 'r': result += '\r'; ++i; break;
                    case 't': result += '\t'; ++i; break;
                    default: result += s[i]; break;
                }
            } else {
                result += s[i];
            }
        }
        return result;
    }
    
    static void skipWhitespace(const std::string& str, size_t& pos) {
        while (pos < str.size() && (str[pos] == ' ' || str[pos] == '\n' || str[pos] == '\r' || str[pos] == '\t')) {
            ++pos;
        }
    }
    
    static Value parseImpl(const std::string& str, size_t& pos) {
        skipWhitespace(str, pos);
        if (pos >= str.size()) return Value();
        
        char c = str[pos];
        
        if (c == 'n') {
            pos += 4; // null
            return Value();
        }
        if (c == 't') {
            pos += 4; // true
            return Value(true);
        }
        if (c == 'f') {
            pos += 5; // false
            return Value(false);
        }
        if (c == '"') {
            return parseString(str, pos);
        }
        if (c == '[') {
            return parseArray(str, pos);
        }
        if (c == '{') {
            return parseObject(str, pos);
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            return parseNumber(str, pos);
        }
        
        return Value();
    }
    
    static Value parseString(const std::string& str, size_t& pos) {
        ++pos; // skip opening quote
        std::string result;
        while (pos < str.size() && str[pos] != '"') {
            if (str[pos] == '\\' && pos + 1 < str.size()) {
                ++pos;
                switch (str[pos]) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    default: result += str[pos]; break;
                }
            } else {
                result += str[pos];
            }
            ++pos;
        }
        ++pos; // skip closing quote
        return Value(result);
    }
    
    static Value parseNumber(const std::string& str, size_t& pos) {
        size_t start = pos;
        if (str[pos] == '-') ++pos;
        while (pos < str.size() && ((str[pos] >= '0' && str[pos] <= '9') || str[pos] == '.')) {
            ++pos;
        }
        return Value(std::stod(str.substr(start, pos - start)));
    }
    
    static Value parseArray(const std::string& str, size_t& pos) {
        ++pos; // skip [
        Array arr;
        skipWhitespace(str, pos);
        if (pos < str.size() && str[pos] == ']') {
            ++pos;
            return Value(arr);
        }
        while (pos < str.size()) {
            arr.push_back(parseImpl(str, pos));
            skipWhitespace(str, pos);
            if (pos < str.size() && str[pos] == ',') {
                ++pos;
                skipWhitespace(str, pos);
            } else {
                break;
            }
        }
        if (pos < str.size() && str[pos] == ']') ++pos;
        return Value(arr);
    }
    
    static Value parseObject(const std::string& str, size_t& pos) {
        ++pos; // skip {
        Object obj;
        skipWhitespace(str, pos);
        if (pos < str.size() && str[pos] == '}') {
            ++pos;
            return Value(obj);
        }
        while (pos < str.size()) {
            skipWhitespace(str, pos);
            if (str[pos] != '"') break;
            Value keyVal = parseString(str, pos);
            std::string key = keyVal.asString();
            skipWhitespace(str, pos);
            if (pos < str.size() && str[pos] == ':') ++pos;
            skipWhitespace(str, pos);
            obj[key] = parseImpl(str, pos);
            skipWhitespace(str, pos);
            if (pos < str.size() && str[pos] == ',') {
                ++pos;
            } else {
                break;
            }
        }
        skipWhitespace(str, pos);
        if (pos < str.size() && str[pos] == '}') ++pos;
        return Value(obj);
    }
};

inline bool loadFromFile(const std::string& filename, Value& out) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    std::stringstream ss;
    ss << file.rdbuf();
    out = Value::parse(ss.str());
    return true;
}

inline bool saveToFile(const std::string& filename, const Value& val) {
    std::ofstream file(filename);
    if (!file.is_open()) return false;
    file << val.serialize();
    return true;
}

} // namespace json

#endif // SIMPLE_JSON_HPP
