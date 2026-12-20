module value_cost;

import fastjsond : Parser, Value;
import core.memory : GC;
import std.datetime.stopwatch : StopWatch, AutoStart;
import std.stdio : writefln;

version (CountNew) {
    extern(C) nothrow @nogc ulong countedCalls();
    extern(C) nothrow @nogc ulong countedBytes();
}

void measure(string name, size_t runs, long expected, scope long delegate() read) {
    foreach (_; 0 .. 10_000)
        if (read() != expected) throw new Exception("wrong warm-up value");
    GC.collect();
    auto gcBefore = GC.allocatedInCurrentThread;
    auto collections = GC.profileStats.numCollections;
    version (CountNew) { auto calls = countedCalls(); auto bytes = countedBytes(); }
    auto watch = StopWatch(AutoStart.yes);
    long sum;
    size_t errors;
    foreach (_; 0 .. runs) {
        long value = read();
        errors += value != expected;
        sum += value;
    }
    watch.stop();
    version (CountNew) { long allocations = countedCalls() - calls, native = countedBytes() - bytes; }
    else { long allocations = -1, native = -1; }
    auto gc = GC.allocatedInCurrentThread - gcBefore;
    auto cycles = GC.profileStats.numCollections - collections;
    writefln("%s,%s,%s,%s,%s,%s,%s,%s,%s,%s", name, runs, watch.peek.total!"nsecs",
             gc, cycles, allocations, native, sum, errors, Value.sizeof);
    if (errors || sum != expected * runs) throw new Exception("wrong measured value");
}

void main() {
    enum input = `{"item":{"n":17},"values":[1,2,3,4,5,6,7,8]}`;
    auto parser = Parser.create();
    auto doc = parser.parse(input);
    if (!doc.valid) throw new Exception("parse failed");
    auto root = doc.root;
    measure("root", 1_000_000, 1, () => doc.root.isObject ? 1L : 0L);
    measure("member", 500_000, 17, () => root["item"]["n"].getInt);
    // Acquire the array after the unrelated member workload, including on the old bridge.
    auto numbers = root["values"];
    measure("index", 500_000, 8, () => numbers[7].getInt);
    measure("iterate8", 150_000, 36, () {
        long total;
        foreach (Value v; numbers) total += v.getInt;
        return total;
    });
    // The setup document stays live; after the first parse the second tape is reused.
    measure("parse-read-release", 100_000, 17, () {
        auto other = parser.parse(input);
        return other.root["item"]["n"].getInt;
    });
}
