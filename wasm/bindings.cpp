#include <emscripten/bind.h>
#include "../include/CAS_API.hpp"
#include <string>


using namespace emscripten;


AST::LaTeXSettings parseLaTeXSettings(val jsObj) {
    AST::LaTeXSettings settings{};
    if (jsObj.isUndefined() || jsObj.isNull()) {
        return settings;
    }

    if (jsObj.hasOwnProperty("delimiter")) {
        settings.delimiter = jsObj["delimiter"].as<AST::LaTeXSettings::Delimiter>();
    }
    if (jsObj.hasOwnProperty("mode")) {
        settings.mode = jsObj["mode"].as<AST::LaTeXSettings::DisplayMode>();
    }
    if (jsObj.hasOwnProperty("multiply")) {
        settings.multiply = jsObj["multiply"].as<AST::LaTeXSettings::MultiplyStyle>();
    }
    if (jsObj.hasOwnProperty("preferRootNotation")) {
        settings.preferRootNotation = jsObj["preferRootNotation"].as<bool>();
    }
    if (jsObj.hasOwnProperty("fracForDivision")) {
        settings.fracForDivision = jsObj["fracForDivision"].as<bool>();
    }
    return settings;
}

EMSCRIPTEN_BINDINGS(cas_module) {
    // 1. Expose the enum classes to JS
    enum_<AST::LaTeXSettings::Delimiter>("Delimiter")
        .value("None", AST::LaTeXSettings::Delimiter::None)
        .value("Dollar", AST::LaTeXSettings::Delimiter::Dollar)
        .value("Bracket", AST::LaTeXSettings::Delimiter::Bracket);

    enum_<AST::LaTeXSettings::DisplayMode>("DisplayMode")
        .value("Inline", AST::LaTeXSettings::DisplayMode::Inline)
        .value("Block", AST::LaTeXSettings::DisplayMode::Block);

    enum_<AST::LaTeXSettings::MultiplyStyle>("MultiplyStyle")
        .value("PreferImplicit", AST::LaTeXSettings::MultiplyStyle::PreferImplicit)
        .value("StrictDot", AST::LaTeXSettings::MultiplyStyle::StrictDot);


    function("canonicalize", optional_override([](const std::string& expr) {
        return CAS::cannonicalize(expr);
    }));
    function("canonicalize", optional_override([](const std::string& expr, bool returnLatex) {
        return CAS::cannonicalize(expr, returnLatex);
    }));
    function("canonicalize", optional_override([](const std::string& expr, bool returnLatex, val settings) {
        return CAS::cannonicalize(expr, returnLatex, parseLaTeXSettings(settings));
    }));


    function("factor", optional_override([](const std::string& expr) {
        return CAS::factor(expr);
    }));
    function("factor", optional_override([](const std::string& expr, bool returnLatex) {
        return CAS::factor(expr, returnLatex);
    }));
    function("factor", optional_override([](const std::string& expr, bool returnLatex, val settings) {
        return CAS::factor(expr, returnLatex, parseLaTeXSettings(settings));
    }));

    function("getRawParsed", optional_override([](const std::string& expr) {
        return CAS::getRawParsed(expr);
    }));
    function("getRawParsed", optional_override([](const std::string& expr, bool returnLatex) {
        return CAS::getRawParsed(expr, returnLatex);
    }));
    function("getRawParsed", optional_override([](const std::string& expr, bool returnLatex, val settings) {
        return CAS::getRawParsed(expr, returnLatex, parseLaTeXSettings(settings));
    }));
}
