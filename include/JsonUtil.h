#ifndef JSON_UTIL_H
#define JSON_UTIL_H

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cctype>

namespace JsonUtil {

inline std::string escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

inline std::string quote(const std::string& s) {
    return "\"" + escape(s) + "\"";
}

inline std::string formatDouble(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

// Parses a JSON array of primitive values (strings, numbers, booleans, null)
// as passed by webview::bind(name, callback) in `req`.
inline std::vector<std::string> parseArgs(const std::string& json) {
    std::vector<std::string> args;
    size_t i = 0;
    size_t n = json.size();

    auto skipWs = [&]() {
        while (i < n && std::isspace(static_cast<unsigned char>(json[i]))) i++;
    };

    skipWs();
    if (i >= n || json[i] != '[') return args;
    i++; // skip '['

    while (i < n) {
        skipWs();
        if (i >= n || json[i] == ']') break;

        if (json[i] == '"') {
            i++; // skip opening '"'
            std::string val;
            while (i < n && json[i] != '"') {
                if (json[i] == '\\' && i + 1 < n) {
                    i++;
                    char esc = json[i];
                    switch (esc) {
                        case '"':  val += '"';  break;
                        case '\\': val += '\\'; break;
                        case '/':  val += '/';  break;
                        case 'b':  val += '\b'; break;
                        case 'f':  val += '\f'; break;
                        case 'n':  val += '\n'; break;
                        case 'r':  val += '\r'; break;
                        case 't':  val += '\t'; break;
                        case 'u':
                            if (i + 4 < n) {
                                std::string hex = json.substr(i + 1, 4);
                                unsigned int code = 0;
                                try { code = std::stoul(hex, nullptr, 16); } catch (...) {}
                                if (code < 0x80) val += static_cast<char>(code);
                                i += 4;
                            }
                            break;
                        default: val += esc; break;
                    }
                } else {
                    val += json[i];
                }
                i++;
            }
            if (i < n && json[i] == '"') i++; // skip closing '"'
            args.push_back(val);
        } else {
            // number, boolean, null, or nested token
            size_t start = i;
            int depth = 0;
            while (i < n) {
                char c = json[i];
                if (c == '[' || c == '{') depth++;
                else if (c == ']' || c == '}') {
                    if (depth == 0) break;
                    depth--;
                } else if (c == ',' && depth == 0) {
                    break;
                }
                i++;
            }
            std::string raw = json.substr(start, i - start);
            // trim trailing whitespace
            while (!raw.empty() && std::isspace(static_cast<unsigned char>(raw.back()))) raw.pop_back();
            if (raw == "null") raw = "";
            args.push_back(raw);
        }

        skipWs();
        if (i < n && json[i] == ',') i++;
    }

    return args;
}

inline std::string argAt(const std::vector<std::string>& args, size_t idx) {
    return idx < args.size() ? args[idx] : "";
}

} // namespace JsonUtil

#endif
