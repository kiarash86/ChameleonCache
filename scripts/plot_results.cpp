#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>

using namespace std;

const int WIDTH = 900;
const int HEIGHT = 520;
const int LEFT = 100;
const int TOP = 75;
const int PLOT_WIDTH = 730;
const int PLOT_HEIGHT = 340;

struct Row
{
    string section;
    string workload;
    string policy;
    int W;
    int E;
    double hitRate;
};

vector<Row> readCsv(const string& filename)
{
    ifstream file(filename);

    if (!file)
        throw runtime_error("Cannot open CSV file: " + filename);

    vector<Row> rows;
    string line;

    getline(file, line);

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);
        vector<string> fields;
        string field;

        while (getline(ss, field, ','))
            fields.push_back(field);

        if (fields.size() != 11)
            throw runtime_error("Invalid CSV row: " + line);

        Row row;

        row.section = fields[0];
        row.workload = fields[1];
        row.policy = fields[2];
        row.W = stoi(fields[3]);
        row.E = stoi(fields[4]);
        row.hitRate = stod(fields[7]);

        rows.push_back(row);
    }

    return rows;
}

void startSvg(ofstream& out, const string& title)
{
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        << "width=\"" << WIDTH << "\" height=\"" << HEIGHT
        << "\" viewBox=\"0 0 900 520\">\n";

    out << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";

    out << "<text x=\"450\" y=\"35\" text-anchor=\"middle\" "
        << "font-family=\"Arial\" font-size=\"22\" font-weight=\"bold\">"
        << title << "</text>\n";
}

void drawYAxis(ofstream& out)
{
    for (int value = 0; value <= 100; value += 20)
    {
        int y = TOP + PLOT_HEIGHT - value * PLOT_HEIGHT / 100;

        out << "<line x1=\"" << LEFT << "\" y1=\"" << y
            << "\" x2=\"" << LEFT + PLOT_WIDTH
            << "\" y2=\"" << y
            << "\" stroke=\"#dddddd\"/>\n";

        out << "<text x=\"" << LEFT - 15 << "\" y=\"" << y + 5
            << "\" text-anchor=\"end\" font-family=\"Arial\" "
            << "font-size=\"13\">" << value << "</text>\n";
    }

    out << "<line x1=\"" << LEFT << "\" y1=\"" << TOP
        << "\" x2=\"" << LEFT << "\" y2=\"" << TOP + PLOT_HEIGHT
        << "\" stroke=\"black\"/>\n";

    out << "<line x1=\"" << LEFT << "\" y1=\"" << TOP + PLOT_HEIGHT
        << "\" x2=\"" << LEFT + PLOT_WIDTH
        << "\" y2=\"" << TOP + PLOT_HEIGHT
        << "\" stroke=\"black\"/>\n";

    out << "<text x=\"25\" y=\"250\" transform=\"rotate(-90 25 250)\" "
        << "text-anchor=\"middle\" font-family=\"Arial\" "
        << "font-size=\"15\">Hit Rate (%)</text>\n";
}

void finishSvg(ofstream& out)
{
    out << "</svg>\n";
}

void barChart(const vector<Row>& rows)
{
    ofstream out("docs/report/charts/workload_comparison.svg");

    if (!out)
        throw runtime_error("Cannot create workload comparison chart.");

    startSvg(out, "Hit Rate Comparison Across Workloads");
    drawYAxis(out);

    vector<string> workloads = {
        "Repeated Hot Set",
        "Sequential Scan",
        "Changing Hot Set"
    };

    vector<string> policies = {
        "FIFO", "LRU", "ADAPTIVE"
    };

    vector<string> colors = {
        "#4e79a7", "#f28e2b", "#59a14f"
    };

    const int groupWidth = PLOT_WIDTH / 3;
    const int barWidth = 45;

    for (int i = 0; i < 3; ++i)
    {
        int center = LEFT + groupWidth * i + groupWidth / 2;

        for (int j = 0; j < 3; ++j)
        {
            double value = -1;

            for (const Row& row : rows)
            {
                if (row.section == "comparison" &&
                    row.workload == workloads[i] &&
                    row.policy == policies[j])
                {
                    value = row.hitRate;
                    break;
                }
            }

            if (value < 0)
                throw runtime_error("Missing comparison data in CSV.");

            int height = static_cast<int>(
                value * PLOT_HEIGHT / 100
            );

            int x = center + (j - 1) * (barWidth + 5) - barWidth / 2;
            int y = TOP + PLOT_HEIGHT - height;

            out << "<rect x=\"" << x << "\" y=\"" << y
                << "\" width=\"" << barWidth << "\" height=\"" << height
                << "\" fill=\"" << colors[j] << "\"/>\n";

            out << "<text x=\"" << x + barWidth / 2
                << "\" y=\"" << y - 7
                << "\" text-anchor=\"middle\" font-family=\"Arial\" "
                << "font-size=\"11\">"
                << fixed << setprecision(2) << value
                << "</text>\n";
        }

        out << "<text x=\"" << center << "\" y=\"445\" "
            << "text-anchor=\"middle\" font-family=\"Arial\" "
            << "font-size=\"12\">" << workloads[i] << "</text>\n";
    }

    for (int i = 0; i < 3; ++i)
    {
        int x = 260 + i * 145;

        out << "<rect x=\"" << x << "\" y=\"475\" width=\"15\" "
            << "height=\"15\" fill=\"" << colors[i] << "\"/>\n";

        out << "<text x=\"" << x + 22 << "\" y=\"488\" "
            << "font-family=\"Arial\" font-size=\"13\">"
            << policies[i] << "</text>\n";
    }

    finishSvg(out);
}

void lineChart(
    const string& filename,
    const string& title,
    const string& xLabel,
    vector<pair<int, double>> points)
{
    if (points.size() < 2)
        throw runtime_error("Not enough data for line chart: " + filename);

    sort(points.begin(), points.end());

    ofstream out(filename);

    if (!out)
        throw runtime_error("Cannot create chart: " + filename);

    startSvg(out, title);
    drawYAxis(out);

    int minX = points.front().first;
    int maxX = points.back().first;

    auto mapX = [&](int value)
    {
        return LEFT + (value - minX) * PLOT_WIDTH / (maxX - minX);
    };

    auto mapY = [&](double value)
    {
        return TOP + PLOT_HEIGHT -
               static_cast<int>(value * PLOT_HEIGHT / 100);
    };

    out << "<text x=\"465\" y=\"510\" text-anchor=\"middle\" "
        << "font-family=\"Arial\" font-size=\"15\">"
        << xLabel << "</text>\n";

    out << "<polyline fill=\"none\" stroke=\"#4e79a7\" "
        << "stroke-width=\"3\" points=\"";

    for (const auto& point : points)
        out << mapX(point.first) << "," << mapY(point.second) << " ";

    out << "\"/>\n";

    for (const auto& point : points)
    {
        int x = mapX(point.first);
        int y = mapY(point.second);

        out << "<circle cx=\"" << x << "\" cy=\"" << y
            << "\" r=\"6\" fill=\"#e15759\"/>\n";

        out << "<text x=\"" << x << "\" y=\"" << y - 13
            << "\" text-anchor=\"middle\" font-family=\"Arial\" "
            << "font-size=\"12\">"
            << fixed << setprecision(2) << point.second
            << "%</text>\n";

        out << "<text x=\"" << x << "\" y=\"445\" "
            << "text-anchor=\"middle\" font-family=\"Arial\" "
            << "font-size=\"12\">" << point.first << "</text>\n";
    }

    finishSvg(out);
}

int main()
{
    try
    {
        filesystem::create_directories("docs/report/charts");

        vector<Row> rows = readCsv("results/adaptive_experiment.csv");

        vector<pair<int, double>> windowPoints;
        vector<pair<int, double>> intervalPoints;

        for (const Row& row : rows)
        {
            if (row.section == "window_sweep")
                windowPoints.push_back({row.W, row.hitRate});

            if (row.section == "interval_sweep")
                intervalPoints.push_back({row.E, row.hitRate});
        }

        barChart(rows);

        lineChart(
            "docs/report/charts/window_size_effect.svg",
            "Effect of Window Size (W) on Hit Rate",
            "Window Size (W)",
            windowPoints
        );

        lineChart(
            "docs/report/charts/evaluation_interval_effect.svg",
            "Effect of Evaluation Interval (E) on Hit Rate",
            "Evaluation Interval (E)",
            intervalPoints
        );

        cout << "CSV data loaded successfully.\n";
        cout << "Three SVG charts generated successfully.\n";

        return 0;
    }
    catch (const exception& error)
    {
        cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
