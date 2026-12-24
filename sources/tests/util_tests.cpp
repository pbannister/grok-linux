#include "cli/intent_cli.h"
#include "core/intent_version.h"
#include "util/checksum.h"
#include "util/clock.h"
#include "util/file_system.h"
#include "util/json.h"
#include "util/process.h"
#include "util/text.h"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

int i_test_failures = 0;

void expect(bool is_condition, const std::string& s_name) {
    if (!is_condition) {
        std::cerr << "FAIL: " << s_name << "\n";
        ++i_test_failures;
    }
}

void test_text() {
    expect("trim" == intent::text_trim("  trim \n"), "text_trim strips whitespace");
    const std::vector<std::string> list_parts = intent::text_split("a:b:c", ':');
    expect(3 == list_parts.size(), "text_split returns three parts");
    expect("a:b:c" == intent::text_join(list_parts, ":"), "text_join rejoins parts");
    expect(intent::text_starts_with("alpha", "al"), "text_starts_with matches");
    expect(!intent::text_starts_with("alpha", "ph"), "text_starts_with rejects mismatch");
    expect(intent::text_ends_with("alpha", "ha"), "text_ends_with matches");
    expect("a.a.a" == intent::text_replace_all("a.a.a", "a", "a"), "text_replace_all same text");
    expect("x-x" == intent::text_replace_all("xax", "a", "-"), "text_replace_all replaces");
    expect("baz bar baz" == intent::text_replace_all("foo bar foo", "foo", "baz"),
           "text_replace_all replaces all matches");
}

void test_clock() {
    expect(intent::clock_utc_is_valid_date("2024-02-29"), "leap day is valid");
    expect(!intent::clock_utc_is_valid_date("2025-02-29"), "non-leap day is invalid");
    expect(!intent::clock_utc_is_valid_date("2025-13-01"), "invalid month is rejected");
    std::string s_result;
    expect(intent::clock_utc_add_days("2024-02-28", 1, s_result) && "2024-02-29" == s_result,
           "date addition crosses leap day");
    expect(intent::clock_utc_add_days("2024-03-01", -1, s_result) && "2024-02-29" == s_result,
           "date subtraction crosses leap day");
    expect(intent::clock_utc_add_days("2023-12-31", 1, s_result) && "2024-01-01" == s_result,
           "date addition crosses year boundary");
    int i_compare = 0;
    expect(intent::clock_utc_compare_dates("2024-01-01", "2024-01-02", i_compare) && 0 > i_compare,
           "date comparison orders earlier date first");
    expect(intent::clock_utc_compare_dates("2024-01-02", "2024-01-02", i_compare) && 0 == i_compare,
           "date comparison sees equal dates");
    const std::string s_timestamp = intent::clock_utc_timestamp();
    expect(20 == s_timestamp.size() && 'Z' == s_timestamp[19],
           "UTC timestamp has the expected shape");
}

void test_checksum() {
    expect("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" ==
               intent::checksum_sha256_hex(""),
           "SHA-256 of empty input");
    expect("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ==
               intent::checksum_sha256_hex("abc"),
           "SHA-256 of abc");
    const std::string s_path = "util_tests_checksum.tmp";
    expect(intent::file_system_write_text(s_path, "abc").is_ok, "write checksum file");
    const intent::checksum_result_o o_result = intent::checksum_sha256_file(s_path);
    expect(o_result.is_ok &&
               "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" == o_result.s_hex,
           "SHA-256 file matches bytes");
    expect(intent::file_system_remove(s_path).is_ok, "remove checksum file");
}

void test_json() {
    const intent::json_parse_result_o o_valid = intent::json_parse("{\"b\":2,\"a\":\"line\\n\"}");
    expect(o_valid.is_ok, "valid JSON object parses");
    expect("{\"a\":\"line\\n\",\"b\":2}\n" == intent::json_write_canonical(o_valid.value),
           "canonical JSON sorts keys and ends with newline");
    expect("{\"a\":\"line\\n\",\"b\":2}" == intent::json_write_compact(o_valid.value),
           "compact JSON has no trailing newline");
    const intent::json_parse_result_o o_duplicate = intent::json_parse("{\"a\":1,\"a\":2}");
    expect(!o_duplicate.is_ok, "duplicate JSON key is rejected");
    const intent::json_parse_result_o o_leading_zero = intent::json_parse("01");
    expect(!o_leading_zero.is_ok, "leading zero number is rejected");
    const intent::json_parse_result_o o_depth = intent::json_parse("[[[1]]]", 2);
    expect(!o_depth.is_ok, "deep JSON nesting is rejected");
    const intent::json_parse_result_o o_size = intent::json_parse("1234567890", 64, 4);
    expect(!o_size.is_ok, "oversize JSON input is rejected");
    const intent::json_parse_result_o o_escape = intent::json_parse("\"\\u0041\"");
    expect(o_escape.is_ok && "A" == o_escape.value.string_data, "unicode escape decodes");
    const intent::json_parse_result_o o_trailing = intent::json_parse("{} {}");
    expect(!o_trailing.is_ok, "trailing JSON content is rejected");
    const intent::json_parse_result_o o_number = intent::json_parse("42");
    expect(o_number.is_ok && "42" == intent::json_write_compact(o_number.value),
           "integer JSON number round-trips");
    const intent::json_parse_result_o o_nested = intent::json_parse("{\"items\":[1]}");
    expect(o_nested.is_ok, "nested JSON parses");
    intent::json_value_o o_copy = o_nested.value;
    o_copy.object_data->fields["items"].array_data->items.push_back(intent::json_make_number(2));
    expect("[1]" == intent::json_write_compact(*intent::json_object_get(o_nested.value, "items")),
           "JSON copy deep-copies nested arrays");
}

void test_file_system() {
    const std::string s_path = "util_tests_file.tmp";
    expect(intent::file_system_remove(s_path).is_ok, "remove stale test file");
    expect(intent::file_system_write_text(s_path, "first").is_ok, "write text file");
    expect(intent::file_system_exists(s_path), "written file exists");
    const intent::file_read_result_o o_first = intent::file_system_read_text(s_path);
    expect(o_first.is_ok && "first" == o_first.s_content, "read text file");
    expect(intent::file_system_write_text_atomic(s_path, "second", 0600).is_ok,
           "atomic write text file");
    const intent::file_read_result_o o_second = intent::file_system_read_text(s_path);
    expect(o_second.is_ok && "second" == o_second.s_content, "read replaced text file");
    struct stat o_stat{};
    expect(0 == ::stat(s_path.c_str(), &o_stat) && 0600 == (o_stat.st_mode & 0777u),
           "atomic write preserves mode 0600");
    expect(intent::file_system_remove(s_path).is_ok, "remove test file");
}

void test_process() {
    const intent::process_result_o o_echo = intent::process_run_argv({"echo", "hello"}, 0);
    expect(o_echo.is_ok && 0 == o_echo.i_exit_code && "hello\n" == o_echo.s_standard_output,
           "process captures stdout");
    const intent::process_result_o o_false = intent::process_run_argv({"false"}, 0);
    expect(!o_false.is_ok && 0 != o_false.i_exit_code, "process reports nonzero exit");
    const intent::process_result_o o_missing =
        intent::process_run_argv({"intent-command-that-does-not-exist"}, 0);
    expect(!o_missing.is_ok && 127 == o_missing.i_exit_code, "process reports missing command");
    if (intent::file_system_exists("/bin/sleep")) {
        const intent::process_result_o o_timeout = intent::process_run_argv({"sleep", "5"}, 50);
        expect(o_timeout.is_timed_out && !o_timeout.is_ok, "process timeout is reported");
    }
}

void test_version() {
    expect(!intent::intent_version_string().empty(), "version string is not empty");
}

} // namespace

int main() {
    test_text();
    test_clock();
    test_checksum();
    test_json();
    test_file_system();
    test_process();
    test_version();
    if (0 != i_test_failures) {
        std::cerr << "util_tests: " << i_test_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "util_tests: ok\n";
    return 0;
}
