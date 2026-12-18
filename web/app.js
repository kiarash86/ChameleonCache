// The page of the cache project (plain JavaScript, no library)
// Every button does what one CLI command does :
//   Create = CREATE   Change mode = MODE   GET / PUT / REMOVE / CLEAR
//   Run workload = REPLAY    Compare = COMPARE (as a chart)
// All the work is done by the C++ program (cham_server); this file only shows the answers.

////////////////////////////////////////////////////////////
function id(name)
{
    return document.getElementById(name);
}

////////////////////////////////////////////////////////////
function val(name)
{
    return id(name).value;
}

////////////////////////////////////////////////////////////
function set_last(text, color)
{
    id("last").textContent = text;
    id("last").className = "last " + color;
}

////////////////////////////////////////////////////////////
function add_log(text)
{
    var l = id("log");

    l.textContent += text + "\n";
    l.scrollTop = l.scrollHeight;
}

////////////////////////////////////////////////////////////
// key and value are one word (the same rule as the CLI and the workload file)
function read_word(name, label)
{
    var t = val(name).trim();

    if (t == "")
    {
        set_last("Error: " + label + " must not be empty.", "red");
        add_log("Error: " + label + " must not be empty.");
        return null;
    }

    if (/\s/.test(t))
    {
        set_last("Error: " + label + " must be one word (no spaces).", "red");
        add_log("Error: " + label + " must be one word (no spaces).");
        return null;
    }

    return t;
}

////////////////////////////////////////////////////////////
// the fields of the three groups of the page
function settings()
{
    return {
        capacity: val("capacity"),
        policy:   val("policy"),
        w:        val("w"),
        e:        val("e"),
        workload: val("workload"),
        requests: val("requests"),
        hot:      val("hot"),
        phase:    val("phase"),
        seed:     val("seed")
    };
}

////////////////////////////////////////////////////////////
// sends one command to the C++ program and shows the answer
function send(cmd, extra)
{
    var p = settings();
    var k;

    for (k in extra)
        p[k] = extra[k];

    p.cmd = cmd;

    fetch("/api",
    {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded" },
        body: new URLSearchParams(p).toString()
    })
    .then(function (r) { return r.json(); })
    .then(show_result)
    .catch(function ()
    {
        set_last("Error: no answer from cham_server (is it running?)", "red");
    });
}

////////////////////////////////////////////////////////////
function show_result(r)
{
    var i;

    if (r.msg != "")
        set_last(r.ok ? r.msg : "Error: " + r.msg, r.color);

    for (i = 0; i < r.log.length; i++)
        add_log(r.log[i]);

    show_state(r.state);

    if (r.chart)
        draw_chart(r.chart);
}

////////////////////////////////////////////////////////////
// redraws the labels and the table from the real cache (live view)
function show_state(s)
{
    var body = id("rows");
    var i, tr, td, cells;

    body.textContent = "";

    if (!s.has)
    {
        id("mode").textContent = "No cache yet.";
        id("order").textContent = "";
        id("stats").textContent = "";
        id("adaptive").textContent = "";
        return;
    }

    id("mode").textContent = "Mode: " + s.mode + "     Cache (" + s.size + "/" + s.capacity + ")"
                             + (s.active != "" ? "     (active: " + s.active + ")" : "");

    id("order").textContent = "Order: " + s.order + "; the last entry is evicted next";

    id("stats").textContent = "Hits: " + s.hits + "     Misses: " + s.misses
                              + "     Evictions: " + s.evictions + "     Hit rate: " + s.rate + "%";

    if (s.adaptive)
        id("adaptive").textContent = "Active policy: " + s.active
                                     + "     Policy changes: " + s.adaptive.switches
                                     + "     Evaluations: " + s.adaptive.evaluations
                                     + "     GETs: " + s.adaptive.gets
                                     + "     (W=" + s.adaptive.w + ", E=" + s.adaptive.e + ")";
    else
        id("adaptive").textContent = "";

    for (i = 0; i < s.rows.length; i++)
    {
        tr = document.createElement("tr");
        cells = [i + 1, s.rows[i].key, s.rows[i].value, s.rows[i].freq, s.rows[i].note];

        if (s.rows[i].victim)               // the entry that goes out next
            tr.className = "victim";

        cells.forEach(function (c)
        {
            td = document.createElement("td");
            td.textContent = c;                  // textContent : a key like <b> is only text
            tr.appendChild(td);
        });

        body.appendChild(tr);
    }
}

////////////////////////////////////////////////////////////
//                    buttons
////////////////////////////////////////////////////////////
function do_create()
{
    send("create", {});
}

////////////////////////////////////////////////////////////
function do_mode()
{
    send("mode", {});
}

////////////////////////////////////////////////////////////
function do_get()
{
    var k = read_word("key", "Key");

    if (k != null)
        send("get", { key: k });
}

////////////////////////////////////////////////////////////
function do_put()
{
    var k = read_word("key", "Key");
    var v;

    if (k == null)
        return;

    v = read_word("value", "Value");

    if (v != null)
        send("put", { key: k, value: v });
}

////////////////////////////////////////////////////////////
function do_remove()
{
    var k = read_word("key", "Key");

    if (k != null)
        send("remove", { key: k });
}

////////////////////////////////////////////////////////////
function do_clear()
{
    send("clear", {});
}

////////////////////////////////////////////////////////////
function do_run()
{
    send("run", {});
}

////////////////////////////////////////////////////////////
function do_compare()
{
    send("compare", {});
}

////////////////////////////////////////////////////////////
// bar chart of the hit rate : groups = workloads, bars = policies
function draw_chart(d)
{
    var cv = id("chart");
    var c = cv.getContext("2d");
    var colors = ["#4e79a7", "#f28e2b", "#e15759", "#59a14f"];
    var left = 45, top = 20;
    var plot_w = cv.width - left - 15;
    var plot_h = cv.height - top - 55;
    var group_w = plot_w / d.groups.length;
    var bar_w = group_w / (d.series.length + 1);
    var g, s, v, x, y, h;

    c.fillStyle = "#161b22";
    c.fillRect(0, 0, cv.width, cv.height);
    c.font = "12px Arial";
    c.textAlign = "right";

    // y axis : 0 20 40 60 80 100
    for (v = 0; v <= 100; v += 20)
    {
        y = top + plot_h - v * plot_h / 100;

        c.strokeStyle = "#30363d";
        c.beginPath();
        c.moveTo(left, y);
        c.lineTo(left + plot_w, y);
        c.stroke();

        c.fillStyle = "#c9d1d9";
        c.fillText(v, left - 6, y + 4);
    }

    c.textAlign = "center";

    for (g = 0; g < d.groups.length; g++)
    {
        for (s = 0; s < d.series.length; s++)
        {
            h = d.rates[g][s] * plot_h / 100;
            x = left + g * group_w + bar_w / 2 + s * bar_w;
            y = top + plot_h - h;

            c.fillStyle = colors[s % 4];
            c.fillRect(x, y, bar_w - 4, h);

            c.fillStyle = "#c9d1d9";
            c.fillText(d.rates[g][s].toFixed(1), x + (bar_w - 4) / 2, y - 4);
        }

        c.fillStyle = "#c9d1d9";
        c.fillText(d.groups[g], left + g * group_w + group_w / 2, top + plot_h + 20);
    }

    // legend
    c.textAlign = "left";

    for (s = 0; s < d.series.length; s++)
    {
        x = left + s * 95;
        y = cv.height - 20;

        c.fillStyle = colors[s % 4];
        c.fillRect(x, y, 12, 12);

        c.fillStyle = "#c9d1d9";
        c.fillText(d.series[s], x + 18, y + 11);
    }
}

////////////////////////////////////////////////////////////
// when the page opens : show the cache of the program (if there is one)
fetch("/state")
    .then(function (r) { return r.json(); })
    .then(show_state)
    .catch(function ()
    {
        set_last("Error: no answer from cham_server (is it running?)", "red");
    });
