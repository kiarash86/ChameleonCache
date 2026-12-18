// Tests of the logic of the web page (the same commands as the buttons, no sockets)
#include "cham/web/web_app.hpp"
#include "helpers/check.hpp"

#include <string>

using namespace std;
using namespace cham::web;

//////////////////////////////////////////////////////////
static bool has(const string &text,const string &part)
{
    return text.find(part)!=string::npos;
}

//////////////////////////////////////////////////////////
static params make(const string &form)
{
    return parse_form(form);
}

//////////////////////////////////////////////////////////
static void test_form_and_json()
{
    params p=parse_form("a=1&b=hello+world%21&c=%7e&flag");

    CHECK_EQ(p["a"],string("1"));
    CHECK_EQ(p["b"],string("hello world!"));
    CHECK_EQ(p["c"],string("~"));
    CHECK(p.count("flag")==1);

    CHECK_EQ(json_str("a\"b\\c\n"),string("\"a\\\"b\\\\c\\n\""));
    CHECK_EQ(json_str("\xff"),string("\"?\""));                 // not valid UTF-8
    CHECK_EQ(json_str("\xc3\xa9"),string("\"\xc3\xa9\""));      // valid UTF-8 stays
}

//////////////////////////////////////////////////////////
static void test_errors()
{
    web_app app;
    string r;

    r=app.handle("get",make("key=a"));
    CHECK(has(r,"\"ok\":false"));
    CHECK(has(r,"Create a cache first."));
    CHECK(has(r,"\"has\":false"));

    r=app.handle("create",make("capacity=0&policy=LRU"));
    CHECK(has(r,"\"ok\":false"));

    r=app.handle("create",make("capacity=abc&policy=LRU"));
    CHECK(has(r,"Capacity must be a whole number"));

    r=app.handle("create",make("capacity=3&policy=XYZ"));
    CHECK(has(r,"policy must be"));

    r=app.handle("create",make("capacity=3&policy=ADAPTIVE&w=0&e=5"));
    CHECK(has(r,"Window W must be between"));

    r=app.handle("nothing",make(""));
    CHECK(has(r,"unknown command"));

    r=app.handle("create",make("capacity=3&policy=LRU"));
    CHECK(has(r,"\"ok\":true"));

    r=app.handle("put",make("key=a+b&value=1"));
    CHECK(has(r,"Key must be one word"));

    r=app.handle("put",make("key=a&value="));
    CHECK(has(r,"Value must not be empty."));
}

//////////////////////////////////////////////////////////
static void test_commands()
{
    web_app app;
    string r;

    r=app.handle("create",make("capacity=2&policy=FIFO"));
    CHECK(has(r,"Cache created successfully (FIFO, capacity 2)."));
    CHECK(has(r,"\"mode\":\"FIFO\""));

    app.handle("put",make("key=a&value=1"));
    app.handle("put",make("key=b&value=2"));

    r=app.handle("put",make("key=c&value=3"));            // full : a is evicted
    CHECK(has(r,"EVICTION: a"));
    CHECK(has(r,"\"evictions\":1"));

    r=app.handle("get",make("key=a"));
    CHECK(has(r,"MISS"));

    r=app.handle("get",make("key=b"));
    CHECK(has(r,"HIT   (value = 2)"));
    CHECK(has(r,"\"hits\":1"));
    CHECK(has(r,"\"victim\":true"));

    r=app.handle("remove",make("key=zzz"));
    CHECK(has(r,"not found"));

    r=app.handle("mode",make("policy=LFU"));
    CHECK(has(r,"Policy changed successfully to LFU."));
    CHECK(has(r,"\"mode\":\"LFU\""));

    r=app.handle("mode",make("policy=LFU"));
    CHECK(has(r,"already using this policy"));

    r=app.handle("clear",make(""));
    CHECK(has(r,"\"size\":0"));
    CHECK(has(r,"\"hits\":0"));
}

//////////////////////////////////////////////////////////
static void test_workload_and_compare()
{
    web_app app;
    string form="capacity=5&policy=ADAPTIVE&w=20&e=5&workload=2&requests=200&hot=4&phase=50&seed=42";
    string r;

    r=app.handle("create",make(form));
    CHECK(has(r,"\"adaptive\":{"));

    r=app.handle("run",make(form));
    CHECK(has(r,"Workload 'Changing Hot Set' finished: 200 requests"));
    CHECK(has(r,"#1  "));

    r=app.handle("compare",make(form));
    CHECK(has(r,"Comparison completed"));
    CHECK(has(r,"\"chart\":{\"groups\":[\"Repeated Hot Set\""));
    CHECK(has(r,"\"series\":[\"FIFO\",\"LRU\",\"LFU\",\"ADAPTIVE\"]"));

    r=app.handle("run",make("workload=9&requests=10&hot=2&phase=5&seed=1"));
    CHECK(has(r,"Workload must be between"));
}

//////////////////////////////////////////////////////////
int main()
{
    test_form_and_json();
    test_errors();
    test_commands();
    test_workload_and_compare();

    return 0;
}
