/* Compile as C, link with the C++ bridge. No assertions disabled by -DNDEBUG. */
#include "api.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "failed: %s\n", #expr); return 1; } } while (0)

int main(void) {
    fj_parser parser = fj_parser_new(0);
    fj_document document = NULL;
    const char json[] = "{\"first\":17,\"other\":42,\"empty\":null}";
    CHECK(parser && fj_parser_parse(parser, json, strlen(json), &document) == FJ_SUCCESS);
    fj_value root = fj_document_root(document), saved, other, empty;
    int64_t number;
    CHECK(fj_value_get_field(root, "first", &saved) == FJ_SUCCESS);
    for (size_t i = 0; i < 600; ++i) {
        CHECK(fj_value_get_field(root, "other", &other) == FJ_SUCCESS);
        CHECK(fj_value_get_int64(other, &number) == FJ_SUCCESS && number == 42);
    }
    CHECK(fj_value_get_int64(saved, &number) == FJ_SUCCESS && number == 17);
    CHECK(fj_value_get_field(root, "empty", &empty) == FJ_SUCCESS && fj_value_is_null(empty));
    fj_value invalid = {0};
    CHECK(!fj_value_is_null(invalid) && !fj_value_is_null(fj_document_root(NULL)));
    CHECK(fj_value_get_int64(invalid, &number) == FJ_ERROR_UNINITIALIZED);
    fj_document_free(document);
    fj_parser_free(parser);
    puts("PASS C opaque value: saved member, JSON null and uninitialized handle");
    return 0;
}
