#include "OperatorDefinitions.hpp"
#include "../include/NodeFactory.hpp"
#include "../Parsing/Parser.hpp"
namespace AST
{

bool AST::SyntaxRule::hasProperty(const OpProperty &property) const
{
    for(const auto& prop:properties)
        if(property == prop)
            return true;
    return false;
}
void SyntaxRule::addProperty(const OpProperty& property)
    {
        if(hasProperty(property))
            return;
        properties.push_back(property);    
    }
void SyntaxRule::removeProperty(const OpProperty& property) {properties.erase(std::remove(properties.begin(), properties.end(), property), properties.end());}

std::string SyntaxRule::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    auto format = getFormat();
    auto serializedName = VariableNode(getName()).toLaTeX(settings);


    if(format == Format::INFIX)
    {
        if(args.size()<2)
            return "";
        std::string res = "\\left(" +args[0]->toLaTeX(settings);
        for(size_t i=1;i<args.size();i++)
            res += "\\right) " + serializedName + " \\left(" + args[i]->toLaTeX(settings);
        return res + "\\right)";
    }
    else if(format == Format::PREFIX)
    {
        if(args.size()!=1)
            return "";
        return serializedName + "\\left("+ args[0]->toLaTeX(settings)+"\\right)";
    }
    else if(format == Format::POSTFIX)
    {
        if(args.size() != 1)
            return "";
        return "\\left(" + args[0]->toLaTeX(settings) + "\\right)" + serializedName+" ";
    }
    else if(format == Format::EXPLICIT_FUNCTION)
    {
        if(args.size()<1)
            return "";
        std::string res = serializedName + "\\left("+ args[0]->toLaTeX(settings);
        for(size_t i=1;i<args.size();i++)
            res += ", " + args[i]->toLaTeX(settings);
        return res + "\\right)";
    }
    return "";
}

SymbolDataAccumulator::SymbolData *SymbolDataAccumulator::getSymbol(const std::string &symbolName)
{
    auto it = map.find(symbolName);
    if (it == map.end()) return nullptr;
    return &(it->second);
}
const SymbolDataAccumulator::SymbolData *SymbolDataAccumulator::getSymbol(const std::string &symbolName) const
{
    auto it = map.find(symbolName);
    if (it == map.end()) return nullptr;
    return &(it->second);
}
void SymbolDataAccumulator::insertOrAccumulate(const std::string &symbolName, SymbolPtr node, std::function<void(InfRational &, InfRational &)> transformation, InfRational originalCoeff, InfRational originalExp)
{
    auto& data = map[symbolName];

    if(!data.originalNode)
    {
        data.originalNode = node;
        data.coeff = originalCoeff;
        data.degree = originalExp;
        return;
    }

    transformation(data.coeff,data.degree);
}
void SymbolDataAccumulator::set(const std::string &symbolName, InfRational coeff, InfRational degree)
{
    SymbolData* data = getSymbol(symbolName);
    if(!data)
        return;

    data->coeff=coeff;
    data->degree = degree;
}
vector<NodePtr> OpDefinition::reduceToSymbols(const OpPtr &op)
{
    const vector<NodePtr>& originalArgs = op->getArguments();
    vector<NodePtr> args;
    args.reserve(originalArgs.size());
    for(size_t i=0;i<originalArgs.size();i++)
    {
        if(!SoftCasting::toSymbol(originalArgs[i]))
            continue;
        args.push_back(originalArgs[i]);
    }
    return args;
}

}
