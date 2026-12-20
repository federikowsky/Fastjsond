module iterator_failure;
import fastjsond : Parser, Value, JsonException, JsonError;
import Compat = fastjsond.std;
import std.stdio : writeln;
extern(C) void fail_next_array();
extern(C) void fail_next_object();

void main() {
    auto parser = Parser.create();
    auto doc = parser.parse(`{"values":[17,42]}`);
    auto values = doc.root["values"];
    int failures;
    void expectNative(scope void delegate() work) {
        try { work(); }
        catch (JsonException ex) { if (ex.error == JsonError.memalloc) return; }
        ++failures;
    }
    void expectOwned(scope void delegate() work) {
        try { work(); }
        catch (Compat.JSONException e) { return; }
        ++failures;
    }
    fail_next_array();
    expectNative({ foreach (Value v; values) throw new Exception("unexpected value"); });
    fail_next_array();
    expectNative({ foreach (size_t i, Value v; values) throw new Exception("unexpected indexed value"); });
    fail_next_object();
    expectNative({ foreach (const(char)[] k, Value v; doc.root) throw new Exception("unexpected member"); });
    fail_next_array();
    expectOwned({ Compat.parseJSON(`{"nested":[17,42]}`); });
    fail_next_object();
    expectOwned({ Compat.parseJSON(`[{"n":17}]`); });

    foreach (Value v; doc.root) throw new Exception("object visited as array");
    foreach (const(char)[] k, Value v; values) throw new Exception("array visited as object");
    foreach (Value v; Value.init) throw new Exception("uninitialized value visited");

    long sum;
    foreach (Value v; values) sum += v.getInt;
    auto owned = Compat.parseJSON(`{"n":[17,42]}`);
    if (sum != 59 || owned["n"][1].integer != 42 || failures)
        throw new Exception("incorrect traversal, failed expectations: " ~ cast(char)('0'+failures));
    writeln("PASS native (three forms) and owned (two nested shapes) iterator failures; subsequent traversal succeeds");
}
