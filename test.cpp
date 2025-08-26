#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <cmath>

struct Bar
{
    std::string date;
    double open;
    double close;
    double high;
    double low;
    double volume;
};

struct Extrema
{
    int index;
    bool is_high;
};

enum ExtremaType
{
    UNKNOWN,
    HH,
    HL,
    LH,
    LL,
};

std::string extremaToString(ExtremaType type)
{
    switch (type)
    {
    case UNKNOWN:
        return "UNKNOWN";
    case HH:
        return "HH";
    case HL:
        return "HL";
    case LH:
        return "LH";
    case LL:
        return "LL";
    default:
        return "UNKNOWN"; // Trường hợp mặc định
    }
}

std::vector<Bar> getDataFromCsv(const std::string &file_path);
std::vector<Extrema> findExtremaPoints(const std::vector<Bar> &data);
std::vector<Extrema> filterExtremaPoints(const std::vector<Bar> &data, const std::vector<Extrema> &raw_extrema_points, double threshold_percent);
std::vector<ExtremaType> classifyExtrema(const std::vector<Bar> &data, const std::vector<Extrema> &filtered_extrema_points);
std::string getMarketStructure(const std::vector<ExtremaType> &classifications);

int main()
{
    std::string file_path = "/Volumes/KINGSTON/Dev/metaqoutes/data_analysis/data/GBPUSD10080.csv";
    std::vector<Bar> data = getDataFromCsv(file_path);
    std::vector<Extrema> raw_extrema_points = findExtremaPoints(data);
    std::vector<Extrema> filtered_extrema_points = filterExtremaPoints(data, raw_extrema_points, 2);
    std::vector<ExtremaType> classifications = classifyExtrema(data, filtered_extrema_points);
    for (const auto &extrema : classifications)
    {

        std::cout << extremaToString(extrema) << "\t";
    }
    // // std::string current_trend = getMarketStructure(classifications);
    // // std::cout << current_trend << std::endl;
    // return 0;
}

std::vector<Bar> getDataFromCsv(const std::string &file_path)
{
    std::vector<Bar> data;
    std::ifstream file(file_path);
    if (!file.is_open())
    {
        std::cerr << "Can't open file!" << std::endl;
        return data;
    };
    std::string line;
    while (std::getline(file, line))
    {
        std::stringstream ss(line);
        std::string cell;
        std::vector<std::string> row;

        while (std::getline(ss, cell, ','))
        {
            row.push_back(cell);
        };
        if (row.size() < 6)
        {
            continue;
        };
        Bar data_row;
        data_row.date = row[0];
        data_row.open = std::stod(row[1]);
        data_row.close = std::stod(row[2]);
        data_row.high = std::stod(row[3]);
        data_row.low = std::stod(row[4]);
        data_row.volume = std::stod(row[5]);
        data.push_back(data_row);
    };
    return data;
}

std::vector<Extrema> findExtremaPoints(const std::vector<Bar> &data)
{
    std::vector<Extrema> extrema_points;
    bool find_high = true;
    for (int i = 1; i < data.size() - 1; ++i)
    {

        if (data[i].close > data[i - 1].close && data[i].close > data[i + 1].close && find_high)
        {
            extrema_points.push_back({static_cast<int>(i), true});
            find_high = false;
        };
        if (data[i].close < data[i - 1].close && data[i].close < data[i + 1].close && !find_high)
        {
            extrema_points.push_back({static_cast<int>(i), false});
            find_high = true;
        };
    };
    return extrema_points;
}

std::vector<Extrema> filterExtremaPoints(const std::vector<Bar> &data, const std::vector<Extrema> &raw_extrema_points, double threshold_percent)
{
    if (raw_extrema_points.size() < 2)
    {
        return raw_extrema_points;
    };
    std::vector<Extrema> filtered_extrema_points;
    filtered_extrema_points.push_back(raw_extrema_points[0]);
    int last_valid_idx = raw_extrema_points[0].index;
    for (size_t i = 1; i < raw_extrema_points.size(); ++i)
    {
        int current_idx = raw_extrema_points[i].index;
        double price_change = std::abs(data[current_idx].close - data[last_valid_idx].close);
        double threshold_value = data[last_valid_idx].close * (threshold_percent / 100.0);
        if (price_change >= threshold_value)
        {
            filtered_extrema_points.push_back(raw_extrema_points[i]);
            last_valid_idx = current_idx;
        };
    };
    return filtered_extrema_points;
}

std::vector<ExtremaType> classifyExtrema(const std::vector<Bar> &data, const std::vector<Extrema> &filtered_extrema_points)
{
    std::vector<ExtremaType> classifications(filtered_extrema_points.size(), UNKNOWN);
    double last_high_price = 0.0;
    double last_low_price = 0.0;

    for (size_t i = 0; i < filtered_extrema_points.size(); ++i)
    {
        int idx = filtered_extrema_points[i].index;
        double price = data[idx].close;
        bool is_a_high = filtered_extrema_points[i].is_high; // Lấy thông tin từ cấu trúc Extrema

        if (is_a_high)
        {
            if (last_high_price == 0.0)
            {
                // Nếu là đỉnh đầu tiên, không thể phân loại
                last_high_price = price;
            }
            else
            {
                classifications[i] = (price > last_high_price) ? HH : LH;
                last_high_price = price;
            }
        }
        else // is_a_low
        {
            if (last_low_price == 0.0)
            {
                // Nếu là đáy đầu tiên, không thể phân loại
                last_low_price = price;
            }
            else
            {
                classifications[i] = (price > last_low_price) ? HL : LL;
                last_low_price = price;
            }
        }
    }
    return classifications;
}

std::string getMarketStructure(const std::vector<ExtremaType> &classifications)
{
    if (classifications.size() < 2)
    {
        return "Unknown";
    };
    ExtremaType last_extrema = classifications.back();
    ExtremaType prev_extrema = classifications[classifications.size() - 2];

    if ((prev_extrema == HL && last_extrema == HH) || (prev_extrema == HH && last_extrema == HL))
    {
        return "Uptrend";
    }
    if ((prev_extrema == LL && last_extrema == LH) || (prev_extrema == LH && last_extrema == LL))
    {
        return "Downtrend";
    }

    return "Sideways or Transitioning";
}