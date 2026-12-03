#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <chrono>

struct TestResult
{
    bool success;
    std::string resultString;
    std::string expectedString;
};

struct TestMetric
{
    TestResult res;
    size_t testNumber;
    std::string rawInput;
    std::string rawExpectedOutput;
    std::string description;
    std::chrono::duration<double,std::milli> timeTaken;
};

class Test
{
    std::vector<TestMetric> tests;

    bool showDescription;
    bool showTime = true;

    std::string formatTestData(const TestMetric& res, bool shorten = false) const;

    static std::ostream* out;

public:
    virtual ~Test() = default;
    
    Test():showDescription(false){tests.reserve(20);}

    virtual TestResult performTest(const std::string& input, const std::string& expected) const = 0;

    void test(const std::string& input, const std::string& expected, const std::string& description);

    virtual std::string getName() const = 0;

    inline void hideDescriptions(){showDescription = false;}
    inline void showDescriptions(){showDescription = true;}
    inline bool toggleDescriptions(){showDescription = !showDescription; return showDescription;}

    const std::vector<TestMetric>& getMetrics() const {return tests;}
    std::vector<TestMetric> getMetrics(bool (*predicate)(const TestMetric&)) const;

    size_t getSuccessfulTestCount() const;

    // default to 1ms
    virtual std::chrono::duration<double,std::milli> maximumExpectedTime() const {return std::chrono::duration<double,std::milli>(5.0);};

    static void setOStream(std::ostream& stream) {out = &stream;}
    
    void printStatus()const;
    void printAnalytics()const;

};