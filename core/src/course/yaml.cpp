#include "omalearn/yaml.h"

#include <charconv>
#include <cstdint>
#include <vector>

namespace omalearn {

using json = nlohmann::json;

YamlError::YamlError(const std::string &message, int line, int column)
    : std::runtime_error("line " + std::to_string(line) + ", column " + std::to_string(column) + ": " + message),
      message(message), line(line), column(column)
{
}

namespace {

struct Line
{
    std::string text;
    /** Leading spaces. */
    int indent = 0;
    /** Nothing but spaces. */
    bool empty = true;
    /** Empty, or only a comment. */
    bool blank = true;
};

bool digits(std::string_view s, std::string_view allowed)
{
    if (s.empty())
        return false;
    for (char c : s)
        if (allowed.find(c) == std::string_view::npos)
            return false;
    return true;
}

void appendUtf8(std::string &out, std::uint32_t cp)
{
    if (cp < 0x80) {
        out += char(cp);
    } else if (cp < 0x800) {
        out += char(0xC0 | (cp >> 6));
        out += char(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += char(0xE0 | (cp >> 12));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    } else {
        out += char(0xF0 | (cp >> 18));
        out += char(0x80 | ((cp >> 12) & 0x3F));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    }
}

std::string trimmed(std::string_view s)
{
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string_view::npos)
        return {};
    const auto b = s.find_last_not_of(" \t");
    return std::string(s.substr(a, b - a + 1));
}

class Reader
{
public:
    explicit Reader(std::string_view text)
    {
        if (text.substr(0, 3) == "\xEF\xBB\xBF")
            text.remove_prefix(3);
        size_t start = 0;
        while (start <= text.size()) {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos)
                end = text.size();
            Line line;
            line.text = std::string(text.substr(start, end - start));
            if (!line.text.empty() && line.text.back() == '\r')
                line.text.pop_back();
            while (line.indent < int(line.text.size()) && line.text[line.indent] == ' ')
                ++line.indent;
            size_t first = line.text.find_first_not_of(" \t");
            line.empty = line.text.find_first_not_of(' ') == std::string::npos;
            line.blank = first == std::string::npos || line.text[first] == '#';
            m_lines.push_back(std::move(line));
            start = end + 1;
        }
    }

    json document()
    {
        skipBlank();
        if (m_i >= m_lines.size())
            return nullptr;
        const std::string &t = m_lines[m_i].text;
        if (t.rfind("---", 0) == 0 || t.rfind("...", 0) == 0 || t.rfind('%', 0) == 0)
            fail("document markers and directives are not supported", m_i, 0);
        json value = block(m_lines[m_i].indent, -1);
        skipBlank();
        if (m_i < m_lines.size())
            fail("unexpected content (check the indentation)", m_i, m_lines[m_i].indent);
        return value;
    }

private:
    [[noreturn]] void fail(const std::string &message, size_t line, size_t column) const
    {
        throw YamlError(message, int(line) + 1, int(column) + 1);
    }

    void skipBlank()
    {
        while (m_i < m_lines.size() && m_lines[m_i].blank)
            ++m_i;
    }

    static bool isDash(const std::string &t, size_t c)
    {
        return c < t.size() && t[c] == '-' && (c + 1 == t.size() || t[c + 1] == ' ');
    }

    /** Where the `:` of a `key: value` line starting at `c` is, or npos. */
    static size_t keyEnd(const std::string &t, size_t c)
    {
        if (c >= t.size())
            return std::string::npos;
        size_t j = c;
        if (t[c] == '"' || t[c] == '\'') {
            const char q = t[c];
            for (j = c + 1; j < t.size(); ++j) {
                if (q == '"' && t[j] == '\\') {
                    ++j;
                } else if (t[j] == q) {
                    if (q == '\'' && j + 1 < t.size() && t[j + 1] == '\'') {
                        ++j;
                        continue;
                    }
                    break;
                }
            }
            if (j >= t.size())
                return std::string::npos;
            for (++j; j < t.size() && t[j] == ' '; ++j) {
            }
            return j < t.size() && t[j] == ':' && (j + 1 == t.size() || t[j + 1] == ' ') ? j : std::string::npos;
        }
        if (std::string_view("[{|>#").find(t[c]) != std::string_view::npos)
            return std::string::npos;
        for (; j < t.size(); ++j) {
            if (t[j] == '#' && j > c && (t[j - 1] == ' ' || t[j - 1] == '\t'))
                return std::string::npos;
            if (t[j] == ':' && (j + 1 == t.size() || t[j + 1] == ' '))
                return j;
        }
        return std::string::npos;
    }

    void checkStart(size_t col)
    {
        const std::string &t = m_lines[m_i].text;
        if (col < t.size() && t[col] == '\t')
            fail("tabs cannot indent; use spaces", m_i, col);
        if (col < t.size() && std::string_view("&*!%@`").find(t[col]) != std::string_view::npos)
            fail(std::string("`") + t[col] + "` (anchors, aliases, tags, directives) is not supported", m_i, col);
        if (col < t.size() && t[col] == '?' && (col + 1 == t.size() || t[col + 1] == ' '))
            fail("complex keys are not supported", m_i, col);
    }

    json block(int indent, int parent)
    {
        checkStart(size_t(indent));
        const std::string &t = m_lines[m_i].text;
        if (isDash(t, size_t(indent)))
            return sequence(indent);
        if (keyEnd(t, size_t(indent)) != std::string::npos)
            return mapping(indent);
        return inlineValue(size_t(indent), parent);
    }

    json sequence(int indent)
    {
        json list = json::array();
        for (;;) {
            skipBlank();
            if (m_i >= m_lines.size() || m_lines[m_i].indent < indent)
                break;
            if (m_lines[m_i].indent > indent)
                fail("unexpected indentation", m_i, m_lines[m_i].indent);
            std::string &t = m_lines[m_i].text;
            if (!isDash(t, size_t(indent)))
                break;
            size_t c = size_t(indent) + 1;
            while (c < t.size() && t[c] == ' ')
                ++c;
            if (c >= t.size() || t[c] == '#') {
                ++m_i;
                skipBlank();
                if (m_i < m_lines.size() && m_lines[m_i].indent > indent)
                    list.push_back(block(m_lines[m_i].indent, indent));
                else
                    list.push_back(nullptr);
            } else {
                // "- key: value" is a mapping whose keys line up with "key".
                t[size_t(indent)] = ' ';
                m_lines[m_i].indent = int(c);
                list.push_back(block(int(c), indent));
            }
        }
        return list;
    }

    json mapping(int indent)
    {
        json map = json::object();
        for (;;) {
            skipBlank();
            if (m_i >= m_lines.size() || m_lines[m_i].indent < indent)
                break;
            if (m_lines[m_i].indent > indent)
                fail("unexpected indentation", m_i, m_lines[m_i].indent);
            checkStart(size_t(indent));
            const std::string &t = m_lines[m_i].text;
            const size_t colon = keyEnd(t, size_t(indent));
            if (colon == std::string::npos)
                fail(isDash(t, size_t(indent)) ? "a list item where a key was expected" : "expected `key: value`", m_i,
                     size_t(indent));
            std::string key;
            if (t[size_t(indent)] == '"' || t[size_t(indent)] == '\'') {
                m_line = m_i;
                m_col = size_t(indent);
                key = quoted();
            } else {
                key = trimmed(std::string_view(t).substr(size_t(indent), colon - size_t(indent)));
            }
            if (map.contains(key))
                fail("duplicate key `" + key + "`", m_i, size_t(indent));
            size_t v = colon + 1;
            while (v < t.size() && t[v] == ' ')
                ++v;
            json value;
            if (v >= t.size() || t[v] == '#') {
                ++m_i;
                skipBlank();
                if (m_i < m_lines.size() && m_lines[m_i].indent > indent)
                    value = block(m_lines[m_i].indent, indent);
                else if (m_i < m_lines.size() && m_lines[m_i].indent == indent && isDash(m_lines[m_i].text, size_t(indent)))
                    value = sequence(indent);
            } else {
                value = inlineValue(v, indent);
            }
            map[key] = std::move(value);
        }
        return map;
    }

    /** A value that starts at column `col` of the current line; leaves `m_i` after it. */
    json inlineValue(size_t col, int parent)
    {
        checkStart(col);
        const std::string &t = m_lines[m_i].text;
        const char c = t[col];
        if (c == '|' || c == '>')
            return blockScalar(col, parent);
        if (c == '[' || c == '{' || c == '"' || c == '\'') {
            m_line = m_i;
            m_col = col;
            json value = c == '[' || c == '{' ? flow() : json(quoted());
            const std::string &rest = m_lines[m_line].text;
            while (m_col < rest.size() && (rest[m_col] == ' ' || rest[m_col] == '\t'))
                ++m_col;
            if (m_col < rest.size() && rest[m_col] != '#')
                fail("unexpected text after the value", m_line, m_col);
            m_i = m_line + 1;
            return value;
        }
        if (keyEnd(t, col) != std::string::npos)
            fail("`: ` inside a value; quote the value", m_i, col);
        std::string text = trimmed(plainCut(t, col));
        const size_t first = m_i;
        size_t breaks = 0;
        for (size_t j = m_i + 1; j < m_lines.size(); ++j) {
            const Line &next = m_lines[j];
            if (next.empty) {
                ++breaks;
                continue;
            }
            if (next.blank || next.indent <= parent)
                break;
            if (keyEnd(next.text, size_t(next.indent)) != std::string::npos)
                fail("`: ` inside a value over several lines; quote it or indent less", j, size_t(next.indent));
            text += breaks ? std::string(breaks, '\n') : std::string(" ");
            text += trimmed(plainCut(next.text, size_t(next.indent)));
            breaks = 0;
            m_i = j;
        }
        ++m_i;
        return resolve(text, first, col);
    }

    static std::string_view plainCut(const std::string &t, size_t col)
    {
        std::string_view s = std::string_view(t).substr(col);
        for (size_t j = 1; j < s.size(); ++j)
            if (s[j] == '#' && (s[j - 1] == ' ' || s[j - 1] == '\t'))
                return s.substr(0, j);
        return s;
    }

    json blockScalar(size_t col, int parent)
    {
        const std::string &t = m_lines[m_i].text;
        const bool folded = t[col] == '>';
        char chomp = 0;
        int explicitIndent = 0;
        size_t j = col + 1;
        for (; j < t.size() && t[j] != ' '; ++j) {
            if ((t[j] == '+' || t[j] == '-') && !chomp)
                chomp = t[j];
            else if (t[j] >= '1' && t[j] <= '9' && !explicitIndent)
                explicitIndent = t[j] - '0';
            else
                fail("bad block scalar header", m_i, j);
        }
        while (j < t.size() && t[j] == ' ')
            ++j;
        if (j < t.size() && t[j] != '#')
            fail("unexpected text after the block scalar header", m_i, j);
        ++m_i;

        int indent = explicitIndent ? std::max(parent, 0) + explicitIndent : -1;
        if (indent < 0) {
            for (size_t k = m_i; k < m_lines.size(); ++k)
                if (!m_lines[k].empty) {
                    indent = m_lines[k].indent;
                    break;
                }
        }
        std::vector<std::string> body;
        if (indent > parent) {
            while (m_i < m_lines.size()) {
                const Line &line = m_lines[m_i];
                if (line.empty)
                    body.emplace_back();
                else if (line.indent >= indent)
                    body.push_back(line.text.substr(size_t(indent)));
                else
                    break;
                ++m_i;
            }
        }
        size_t trailing = 0;
        while (!body.empty() && body.back().empty()) {
            body.pop_back();
            ++trailing;
        }
        std::string out;
        if (!folded) {
            for (size_t k = 0; k < body.size(); ++k)
                out += (k ? "\n" : "") + body[k];
        } else {
            size_t k = 0;
            for (; k < body.size() && body[k].empty(); ++k)
                out += '\n';
            bool prevNormal = false;
            size_t empties = 0;
            bool started = false;
            for (; k < body.size(); ++k) {
                if (body[k].empty()) {
                    ++empties;
                    continue;
                }
                const bool normal = body[k][0] != ' ' && body[k][0] != '\t';
                if (started) {
                    if (prevNormal && normal)
                        out += empties ? std::string(empties, '\n') : std::string(" ");
                    else
                        out += std::string(empties + 1, '\n');
                }
                out += body[k];
                started = true;
                prevNormal = normal;
                empties = 0;
            }
        }
        if (body.empty())
            return chomp == '+' ? std::string(trailing, '\n') : std::string();
        if (chomp == '-')
            return out;
        if (chomp == '+')
            return out + "\n" + std::string(trailing, '\n');
        return out + "\n";
    }

    // --- Flow context: a cursor that may run over several lines ---------------------------

    char peek() const
    {
        if (m_line >= m_lines.size())
            return '\0';
        const std::string &t = m_lines[m_line].text;
        return m_col < t.size() ? t[m_col] : '\n';
    }

    void skipSpace()
    {
        for (;;) {
            const char c = peek();
            if (c == ' ' || c == '\t') {
                ++m_col;
            } else if (c == '\n') {
                ++m_line;
                m_col = 0;
            } else if (c == '#' && (m_col == 0 || m_lines[m_line].text[m_col - 1] == ' ' ||
                                    m_lines[m_line].text[m_col - 1] == '\t')) {
                m_col = m_lines[m_line].text.size();
            } else {
                return;
            }
        }
    }

    json flow()
    {
        skipSpace();
        const char open = peek();
        if (open == '\0')
            fail("unexpected end of the file", m_line, m_col);
        if (open == '"' || open == '\'')
            return quoted();
        if (open != '[' && open != '{')
            return resolve(plainFlow(false), m_line, m_col);
        const char close = open == '[' ? ']' : '}';
        const size_t line = m_line, col = m_col;
        ++m_col;
        json out = open == '[' ? json::array() : json::object();
        for (;;) {
            skipSpace();
            if (peek() == '\0')
                fail(std::string("no closing `") + close + "`", line, col);
            if (peek() == close) {
                ++m_col;
                return out;
            }
            if (open == '[') {
                out.push_back(flow());
            } else {
                const size_t keyLine = m_line, keyCol = m_col;
                const std::string key = peek() == '"' || peek() == '\'' ? quoted() : plainFlow(true);
                skipSpace();
                if (peek() != ':')
                    fail("expected `:` after the key", m_line, m_col);
                ++m_col;
                skipSpace();
                json value = peek() == ',' || peek() == '}' ? json(nullptr) : flow();
                if (out.contains(key))
                    fail("duplicate key `" + key + "`", keyLine, keyCol);
                out[key] = std::move(value);
            }
            skipSpace();
            if (peek() == ',')
                ++m_col;
            else if (peek() == ':' && open == '[')
                fail("`key: value` directly inside [ ]; wrap it in { }", m_line, m_col);
            else if (peek() != close)
                fail(std::string("expected `,` or `") + close + "` (quote values that run over several lines)", m_line,
                     m_col);
        }
    }

    std::string plainFlow(bool key)
    {
        const std::string &t = m_lines[m_line].text;
        const size_t start = m_col;
        if (std::string_view("&*!%@`|>").find(t[start]) != std::string_view::npos)
            fail(std::string("`") + t[start] + "` is not supported here", m_line, start);
        size_t j = start;
        for (; j < t.size(); ++j) {
            const char c = t[j];
            if (c == ',' || c == '[' || c == ']' || c == '{' || c == '}')
                break;
            if (c == ':' && (j + 1 == t.size() || std::string_view(" ,[]{}").find(t[j + 1]) != std::string_view::npos))
                break;
            if (c == '#' && j > start && (t[j - 1] == ' ' || t[j - 1] == '\t'))
                break;
        }
        m_col = j;
        std::string text = trimmed(std::string_view(t).substr(start, j - start));
        if (text.empty())
            fail(key ? "expected a key" : "expected a value", m_line, start);
        return text;
    }

    std::string quoted()
    {
        const char q = peek();
        const size_t line = m_line, col = m_col;
        ++m_col;
        std::string out;
        for (;;) {
            const char c = peek();
            if (c == '\0')
                fail("unterminated string", line, col);
            if (c == '\n') {
                while (!out.empty() && (out.back() == ' ' || out.back() == '\t'))
                    out.pop_back();
                size_t breaks = 0;
                ++m_line;
                m_col = 0;
                while (m_line < m_lines.size() && m_lines[m_line].text.find_first_not_of(" \t") == std::string::npos) {
                    ++breaks;
                    ++m_line;
                }
                if (m_line >= m_lines.size())
                    fail("unterminated string", line, col);
                skipIndent();
                out += breaks ? std::string(breaks, '\n') : std::string(" ");
                continue;
            }
            ++m_col;
            if (c == q) {
                if (q == '\'' && peek() == '\'') {
                    out += '\'';
                    ++m_col;
                    continue;
                }
                return out;
            }
            if (c == '\\' && q == '"')
                escape(out);
            else
                out += c;
        }
    }

    void skipIndent()
    {
        while (peek() == ' ' || peek() == '\t')
            ++m_col;
    }

    void escape(std::string &out)
    {
        const char e = peek();
        if (e == '\n') {
            ++m_line;
            m_col = 0;
            skipIndent();
            return;
        }
        ++m_col;
        auto hex = [&](int n) {
            const std::string &t = m_lines[m_line].text;
            if (m_col + size_t(n) > t.size() || !digits(std::string_view(t).substr(m_col, size_t(n)), "0123456789abcdefABCDEF"))
                fail("bad escape", m_line, m_col);
            const std::uint32_t cp = std::uint32_t(std::stoul(t.substr(m_col, size_t(n)), nullptr, 16));
            m_col += size_t(n);
            appendUtf8(out, cp);
        };
        switch (e) {
        case '0': out += '\0'; break;
        case 'a': out += '\a'; break;
        case 'b': out += '\b'; break;
        case 't': case '\t': out += '\t'; break;
        case 'n': out += '\n'; break;
        case 'v': out += '\v'; break;
        case 'f': out += '\f'; break;
        case 'r': out += '\r'; break;
        case 'e': out += '\x1b'; break;
        case ' ': case '"': case '/': case '\\': out += e; break;
        case 'N': appendUtf8(out, 0x85); break;
        case '_': appendUtf8(out, 0xA0); break;
        case 'L': appendUtf8(out, 0x2028); break;
        case 'P': appendUtf8(out, 0x2029); break;
        case 'x': hex(2); break;
        case 'u': hex(4); break;
        case 'U': hex(8); break;
        default: fail(std::string("unknown escape `\\") + e + "`", m_line, m_col - 1);
        }
    }

    /** The YAML 1.2 core schema for a plain scalar. */
    json resolve(const std::string &s, size_t line, size_t col) const
    {
        if (s.empty() || s == "~" || s == "null" || s == "Null" || s == "NULL")
            return nullptr;
        if (s == "true" || s == "True" || s == "TRUE")
            return true;
        if (s == "false" || s == "False" || s == "FALSE")
            return false;
        std::string_view v = s;
        const bool sign = v[0] == '+' || v[0] == '-';
        const std::string_view body = sign ? v.substr(1) : v;
        for (const char *special : {".inf", ".Inf", ".INF", ".nan", ".NaN", ".NAN"})
            if (body == special)
                fail("infinity and NaN are not supported", line, col);
        if (!sign && body.size() > 2 && body[0] == '0' && (body[1] == 'x' || body[1] == 'o')) {
            const bool isHex = body[1] == 'x';
            if (digits(body.substr(2), isHex ? "0123456789abcdefABCDEF" : "01234567")) {
                std::int64_t n = 0;
                const auto r = std::from_chars(body.data() + 2, body.data() + body.size(), n, isHex ? 16 : 8);
                if (r.ec == std::errc())
                    return n;
            }
            return s;
        }
        if (digits(body, "0123456789")) {
            std::int64_t n = 0;
            const auto r = std::from_chars(v.data() + (v[0] == '+'), v.data() + v.size(), n);
            if (r.ec == std::errc())
                return n;
        }
        if (isFloat(body)) {
            double d = 0;
            const std::string_view f = v[0] == '+' ? v.substr(1) : v;
            const auto r = std::from_chars(f.data(), f.data() + f.size(), d);
            if (r.ec == std::errc() && r.ptr == f.data() + f.size())
                return d;
        }
        return s;
    }

    static bool isFloat(std::string_view s)
    {
        size_t j = 0, whole = 0, frac = 0;
        while (j < s.size() && s[j] >= '0' && s[j] <= '9')
            ++j, ++whole;
        if (j < s.size() && s[j] == '.') {
            ++j;
            while (j < s.size() && s[j] >= '0' && s[j] <= '9')
                ++j, ++frac;
        }
        if (whole + frac == 0)
            return false;
        if (j < s.size() && (s[j] == 'e' || s[j] == 'E')) {
            ++j;
            if (j < s.size() && (s[j] == '+' || s[j] == '-'))
                ++j;
            if (j >= s.size())
                return false;
            while (j < s.size() && s[j] >= '0' && s[j] <= '9')
                ++j;
        }
        return j == s.size();
    }

    std::vector<Line> m_lines;
    size_t m_i = 0;
    size_t m_line = 0;
    size_t m_col = 0;
};

} // namespace

json parseYaml(std::string_view text)
{
    return Reader(text).document();
}

} // namespace omalearn
