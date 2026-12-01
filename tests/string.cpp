#include <acul/cstring.hpp>
#include <acul/utility.hpp>
#include <acul/set.hpp>
#include <acul/string/refstring.hpp>
#include <acul/string/sstream.hpp>
#include <acul/string/string.hpp>
#include <acul/string/string_view.hpp>
#include <acul/string/string_view_pool.hpp>
#include <acul/string/utils.hpp>
#include <cassert>

void test_basic_string()
{
    acul::string str("hello");
    assert(str.size() == 5);
    assert(str == "hello");

    acul::string copy = str;
    assert(copy == "hello");

    str += " world";
    assert(str == "hello world");

    copy = acul::move(str);
    assert(copy == "hello world");

    acul::set<acul::string> extensions{"VK_KHR_surface"};
    assert(extensions.find("VK_KHR_surface") != extensions.end());
    assert(extensions.find("VK_KHR_surface_maintenance1") == extensions.end());

    // Shrinking does not change the allocation class, so a short string can still use heap storage.
    // Copy assignment must inspect that class and deeply copy the heap allocation.
    acul::string heap_short = "This string begins long enough to require heap storage";
    heap_short.resize(17u);
    acul::string heap_short_copy;
    heap_short_copy = heap_short;
    assert(heap_short_copy == heap_short);
    assert(heap_short_copy.c_str() != heap_short.c_str());

    // Read-only literal storage has a long representation too, even when its contents fit SSO.
    acul::string literal_copy;
    const acul::string literal = "PMingLiU-ExtB";
    literal_copy = literal;
    assert(literal_copy == literal);

    // Concatenation must never reuse and mutate spare capacity owned by the const left operand.
    acul::string base_path = "C:\\Users\\wusik\\Documents\\code\\app3d\\assets";
    base_path.reserve(128u);
    const acul::string search_path = base_path + "\\*";
    assert(base_path == "C:\\Users\\wusik\\Documents\\code\\app3d\\assets");
    assert(search_path == "C:\\Users\\wusik\\Documents\\code\\app3d\\assets\\*");
}

void test_refstring()
{
    using namespace acul;

    {
        refstring str1("hello");
        assert(str1.c_str() != nullptr);
        assert(acul::string(str1.c_str()) == "hello");

        // Copy
        refstring str2 = str1;
        assert(str2.c_str() == str1.c_str());
        assert(acul::string(str2.c_str()) == "hello");

        // Assign
        refstring str3;
        str3 = str2;
        assert(str3.c_str() == str1.c_str());
        assert(acul::string(str3.c_str()) == "hello");

        str3 = "world";
        assert(acul::string(str3.c_str()) == "world");
        assert(str3.c_str() != str1.c_str());
    }
}

void test_sstream()
{
    {
        acul::stringstream ss;
        ss << 0.6f << ' ' << -0.8f << ' ' << 1.0000000000000002 << ' ' << 1e-20f;
        assert(ss.str() == "0.6 -0.8 1.0000000000000002 1e-20");
    }
    {
        acul::stringstream ss;
        ss << "Hello" << " " << 123 << '1';
        assert(ss.str() == "Hello 1231");

        ss.clear();
        assert(ss.str().empty());
    }
    {
        acul::string_view view = "hello_view";
        acul::stringstream ss;
        ss << view;
        assert(ss.str() == "hello_view");
    }
}

void test_string_view_pool()
{
    {
        acul::string_view_pool<char> pool;
        pool.reserve(32);
        assert(pool.empty());

        pool.push("hello", 5);
        pool.push("world", 5);

        assert(pool.size() == 2);
        assert(acul::string(pool[0]) == "hello");
        assert(acul::string(pool[1]) == "world");

        pool.clear();
        assert(pool.empty());
    }
    {

        acul::string_view_pool<char> pool;
        pool.reserve(5);
        pool.push("abc", 3);
        assert(pool.size() == 1);
        assert(strcmp(pool[0].data(), "abc") == 0);

        pool.push("defg", 4);
        assert(pool.size() == 2);
        assert(strcmp(pool[1].data(), "defg") == 0);
        assert(strcmp(pool[0].data(), "abc") == 0);
    }
}

void test_string_view()
{
    acul::string_view sv("hello world");
    assert(sv.size() == 11);
    assert(sv.substr(0, 5) == "hello");

    assert(*sv.begin() == 'h');
    assert(*(sv.end() - 1) == 'd');

    auto find_pos = sv.find('w');
    assert(find_pos != acul::string::npos);

    acul::string_view sv_default;
    assert(sv_default.empty());

    acul::string_view sv_null(nullptr);
    assert(sv_null.empty());

    acul::string_view sv2("hello");
    acul::string_view sub = sv2.substr(10);
    assert(sub.empty());

    size_t pos = sv.find('z');
    assert(pos == acul::string::npos);
}

void test_utils()
{
    // utf8_to_utf16 / utf16_to_utf8
    acul::string utf8 = "Hello";
    acul::u16string utf16 = acul::utf8_to_utf16(utf8);
    acul::string back_to_utf8 = acul::utf16_to_utf8(utf16);
    assert(utf8 == back_to_utf8);
    const acul::string unicode = "Р СџРЎР‚Р С‘Р Р†Р ВµРЎвЂљ РґС‘вЂ“Р·вЂўРЉ СЂСџВ§Р„";
    const auto unicode16 = acul::utf8_to_utf16(unicode);
    assert(unicode16 == u"Р СџРЎР‚Р С‘Р Р†Р ВµРЎвЂљ РґС‘вЂ“Р·вЂўРЉ СЂСџВ§Р„");
    assert(acul::utf16_to_utf8(unicode16) == unicode);
    const acul::u16string boundaries = u"\x007F\x0080\x07FF\x0800\xD7FF\xE000\xFFFF\U00010000\U0010FFFF";
    assert(acul::utf8_to_utf16(acul::utf16_to_utf8(boundaries)) == boundaries);
    const acul::string embedded_zero("a\0b", 3);
    assert(acul::utf16_to_utf8(acul::utf8_to_utf16(embedded_zero)) == embedded_zero);
    for (const char *invalid : {"\x80", "\xC0\xAF", "\xF0\x9F", "\xED\xA0\x80", "\xF4\x90\x80\x80"})
    {
        bool rejected = false;
        try
        {
            acul::utf8_to_utf16(invalid);
        }
        catch (const acul::runtime_error &)
        {
            rejected = true;
        }
        assert(rejected);
    }
    for (const char16_t *invalid : {u"\xD800", u"\xDC00", u"\xD800x"})
    {
        bool rejected = false;
        try
        {
            acul::utf16_to_utf8(invalid);
        }
        catch (const acul::runtime_error &)
        {
            rejected = true;
        }
        assert(rejected);
    }

    // trim
    acul::string trimmed = acul::trim(acul::string("  hello world   "));
    assert(trimmed == "hello world");

    acul::u16string trimmed16 = acul::trim(acul::utf8_to_utf16("  hello world   "));
    assert(acul::utf16_to_utf8(trimmed16) == "hello world");

    // format
    acul::string fmt = acul::format("Value: %d", 123);
    assert(fmt == "Value: 123");

    // to_string
    acul::string num_str = acul::to_string(42);
    assert(num_str == "42");
    assert(acul::to_string(acul::numeric_limits<int>::min()) == "-2147483648");
    assert(acul::to_string(-1000000000) == "-1000000000");
    assert(acul::to_string(acul::numeric_limits<long long>::min()) == "-9223372036854775808");
    assert(acul::to_string(acul::numeric_limits<unsigned long long>::max()) == "18446744073709551615");
    assert(acul::to_string(u8{255}) == "255");
    assert(acul::to_string(u16{65535}) == "65535");
    assert(acul::to_string(i8{-128}) == "-128");
    assert(acul::to_string(i16{-32768}) == "-32768");
    char guarded[13];
    acul::memset(guarded, '#', sizeof(guarded));
    const int guarded_size = acul::to_string(acul::numeric_limits<int>::min(), guarded + 1);
    assert(guarded_size == 11 && guarded[0] == '#' && guarded[12] == '#');

    char decimal_buffer[64];
    assert(acul::to_string(-0.0, decimal_buffer, sizeof(decimal_buffer), 0) == 2);
    assert(strcmp(decimal_buffer, "-0") == 0);
    assert(acul::to_string(0.125, decimal_buffer, 5, 0) == 0);
    assert(acul::to_string(0.125, decimal_buffer, 6, 0) == 5);
    assert(strcmp(decimal_buffer, "0.125") == 0);
    int decimal_size = acul::to_string(350.65f, decimal_buffer, sizeof(decimal_buffer), 5);
    assert(acul::string(decimal_buffer, decimal_size) == "350.64999");
    decimal_size = acul::to_string(350.65, decimal_buffer, sizeof(decimal_buffer), 5);
    assert(acul::string(decimal_buffer, decimal_size) == "350.65000");

    // to_u16string
    acul::u16string num_u16 = acul::to_u16string(42);
    assert(acul::utf16_to_utf8(num_u16) == "42");

    // stoi
    const char *str = "1234";
    int value = 0;
    bool ok = acul::stoi(str, value);
    assert(ok && value == 1234);

    // stoull
    const char *str2 = "123456789";
    unsigned long long uvalue = 0;
    ok = acul::stoull(str2, uvalue);
    assert(ok && uvalue == 123456789ull);
    const char *max_uvalue = " 00018446744073709551615/";
    assert(acul::stoull(max_uvalue, uvalue));
    assert(uvalue == acul::numeric_limits<unsigned long long>::max() && *max_uvalue == '/');
    for (const char *input : {"18446744073709551616", "184467440737095516150", "  /", ""})
    {
        const char *cursor = input;
        uvalue = 42;
        assert(!acul::stoull(cursor, uvalue));
        assert(cursor == input && uvalue == 42);
    }

    // stoull_hex (ptr)
    const char *strP = "0xDEADBEEF";
    void *addr = nullptr;

    ok = acul::stoull_hex(strP, addr);
    assert(ok);
    assert(reinterpret_cast<u64>(addr) == 0xDEADBEEFull);

    // stof
    const char *str3 = "3.14";
    float fvalue = 0.0f;
    ok = acul::stof(str3, fvalue);
    assert(ok && (fvalue > 3.13f && fvalue < 3.15f));

    const auto check_double = [](const char *text, size_t length, f64 expected)
    {
        const char *cursor = text;
        f64 parsed = 0;
        assert(acul::stod(cursor, text + length, parsed));
        assert(cursor == text + length && parsed == expected);
    };
    check_double(".125+2", 4, 0.125);
    check_double("9007199254740993", 16, 9007199254740992.0);
    check_double("9007199254740995", 16, 9007199254740996.0);
    check_double("4.9406564584124654e-324", 23, acul::numeric_limits<f64>::denorm_min());
    check_double("1.7976931348623157e308", 22, acul::numeric_limits<f64>::max());
    for (const char *text : {"1e309", "1e-9999", "."})
    {
        const char *cursor = text;
        f64 parsed = 42;
        assert(!acul::stod(cursor, text + acul::null_terminated_length(text), parsed));
        assert(cursor == text && parsed == 42);
    }

    // str_range
    const char *str4 = "hello";
    acul::string range = acul::strip_controls(str4);
    assert(range == "hello");

    // trim_end
    acul::string trimEnd = acul::trim_end(acul::string("hello   "));
    assert(trimEnd == "hello");

    acul::string zero = acul::to_string(0);
    assert(zero == "0");

    // Negative
    acul::string negative = acul::to_string(-12345);
    assert(negative == "-12345");

}

void test_string()
{
    test_refstring();
    test_basic_string();
    test_sstream();
    test_string_view_pool();
    const char bytes[] = {'a', '\0', 'b', 'c'};
    acul::string_view bounded(bytes, 3);
    assert(bounded.find(acul::string_view(bytes + 1, 2)) == 1);
    assert(bounded.find("bc") == acul::string_view::npos);
    assert(bounded.find("", 3) == 3);
    test_string_view();
    test_utils();
}
