#include "Test.hpp"
#include <algorithm>
#include <cmath>


std::ostream* Test::out = &std::cout;

std::string Test::formatTestData(const TestMetric& metric, bool shorten) const
{
    auto res = metric.res;

    std::string out = std::to_string(metric.testNumber) + ". [" + std::string(res.success? "P":"FAIL") + "]";
    
    if(!shorten)
    {
        out += " [ " + metric.rawInput + " -> " + metric.rawExpectedOutput + " ]";
    
        // if the strings don't literally match, show the result, otherwise, don't because it's redundant
        if(res.resultString == metric.rawExpectedOutput)
            out += " | Result == Expected string";
        else
            out += " | Result: [" + res.resultString + "]";

        if(!res.success)
            out += " | Expected: [" + res.expectedString + "]";
    }

    if(showTime)
        out += " | Time taken: " + std::to_string(metric.timeTaken.count()) + "ms";
        
    if(showDescription)
        out += " | Description: " + metric.description;
    
    
    return out;
}

void Test::test(const std::string &input ,const std::string &expected, const std::string &description)
{
    const auto start = std::chrono::steady_clock::now();
    TestResult res = performTest(input,expected);
    const auto end = std::chrono::steady_clock::now();
    std::chrono::duration<double,std::milli> timeTaken = end-start;

    TestMetric metric = {res,tests.size()+1,input,expected,description,timeTaken};
    tests.push_back(metric);

    *out << formatTestData(metric)<< std::endl;

}

std::vector<TestMetric> Test::getMetrics(bool (*predicate)(const TestMetric &)) const
{
    if(predicate == nullptr)
        return tests; // no conditions means just return directly

    std::vector<TestMetric> res;
    
    for(const auto& test:tests)
        if(predicate(test))
            res.push_back(test);
    
    return res;
}

size_t Test::getSuccessfulTestCount() const
{
    size_t n = 0;
    
    for(const auto& test:tests)
    {
        if(test.res.success)
            ++n;
    }

    return n;
}

void Test::printStatus() const
{
    size_t successfulTests = getSuccessfulTestCount();
    size_t totalTests = tests.size();
    *out << "'" << getName() << "' success: " << successfulTests << " / " << totalTests << " (" << 100 * successfulTests/(totalTests<=0? 1:totalTests) << "%)" << std::endl;
}


void Test::printAnalytics() const
{
    const size_t totalTests = tests.size();
    const size_t successfulTests = getSuccessfulTestCount();

    *out << "'" << getName() << "' success: "
              << successfulTests << " / " << totalTests
              << " (" << 100 * successfulTests / (totalTests == 0 ? 1 : totalTests)
              << "%)" << std::endl;

    if (tests.empty())
        return;

    auto sortedTests = tests;
    std::sort(sortedTests.begin(), sortedTests.end(),
        [](const TestMetric& a, const TestMetric& b)
        {
            return a.timeTaken < b.timeTaken;
        });

    const auto maximumExpected = maximumExpectedTime();

    size_t under1ms = 0;
    size_t underExpected = 0;
    size_t aboveExpected = 0;

    double totalTime = 0.0;

    for (const auto& test : tests)
    {
        totalTime += test.timeTaken.count();

        if (test.timeTaken < std::chrono::milliseconds(1))
            ++under1ms;

        if (test.timeTaken <= maximumExpected)
            ++underExpected;
        else
            ++aboveExpected;
    }

    const auto percentile = [&](double p)
    {
        const size_t index = static_cast<size_t>(
            std::ceil(p * sortedTests.size()) - 1
        );

        return sortedTests[index].timeTaken.count();
    };

    const double median =
        sortedTests.size() % 2 == 0
        ? (sortedTests[sortedTests.size() / 2 - 1].timeTaken.count()
           + sortedTests[sortedTests.size() / 2].timeTaken.count()) / 2.0
        : sortedTests[sortedTests.size() / 2].timeTaken.count();

    const auto percentage = [totalTests](size_t count)
    {
        return 100.0 * count / totalTests;
    };

    *out << "\n\tPerformance Analytics" << std::endl;

    auto ninetyFifth = percentile(0.95);

    *out << "Average: " << totalTime / totalTests << " ms | ";
    *out << "Median: " << median << " ms | ";
    *out << "P95: " << ninetyFifth << " ms | ";
    *out << "P99: " << percentile(0.99) << " ms | ";
    *out << "Maximum: " << sortedTests.back().timeTaken.count() << " ms\n";

    *out << "\n\tExecution Distribution" << std::endl;

    *out << "Under 1 ms: "
              << under1ms << " (" << percentage(under1ms) << "%) | ";

    *out << "Within expected maximum (" << maximumExpected.count() << " ms): "
              << underExpected << " (" << percentage(underExpected) << "%) | ";

    *out << "Above expected maximum: "
              << aboveExpected << " (" << percentage(aboveExpected) << "%)\n";

    auto failures = getMetrics(
        [](const TestMetric& test) { return !test.res.success; }
    );

    if (!failures.empty())
    {
        const short maximumFailsToShow = 20;

        *out << "\n\tFailing tests:\n";
        short fails = 0;
        for (const auto& test : failures)
        {
            *out << formatTestData(test) << std::endl;
            fails++;
            if(fails >= maximumFailsToShow)
                break;
        }
    }
    if (sortedTests[sortedTests.size()-1].timeTaken.count() > ninetyFifth && ninetyFifth > std::chrono::milliseconds(1).count())
    {
        const short maximumSlowsToShow = 20;
        *out << "\n\tSlowest tests (Top " << maximumSlowsToShow << " 95th percentile and above) from slowest to fastest:\n";

        size_t count = 0;

        for (auto it = sortedTests.rbegin(); it != sortedTests.rend(); ++it)
        {
            if (it->timeTaken.count() <= ninetyFifth||
                count >= maximumSlowsToShow)
                break;

            *out << formatTestData(*it,true) << std::endl;
            ++count;
        }
    }
}

