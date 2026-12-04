#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace
{
    class ExpressionParser
    {
    public:
        ExpressionParser(std::wstring const& expression, bool degrees)
            : m_expression(expression), m_degrees(degrees)
        {
        }

        double Parse()
        {
            double value = ParseExpression();
            SkipWhitespace();
            if (m_position != m_expression.size())
            {
                throw std::invalid_argument("Unexpected token");
            }
            if (!std::isfinite(value))
            {
                throw std::domain_error("Result is out of range");
            }
            return value;
        }

    private:
        double ParseExpression()
        {
            double value = ParseTerm();
            while (true)
            {
                if (Consume(L'+')) value += ParseTerm();
                else if (Consume(L'-')) value -= ParseTerm();
                else return value;
            }
        }

        double ParseTerm()
        {
            double value = ParseUnary();
            while (true)
            {
                if (Consume(L'*')) value *= ParseUnary();
                else if (Consume(L'/'))
                {
                    double divisor = ParseUnary();
                    if (divisor == 0.0) throw std::domain_error("Division by zero");
                    value /= divisor;
                }
                else if (ConsumeWord(L"mod"))
                {
                    double divisor = ParseUnary();
                    if (divisor == 0.0) throw std::domain_error("Division by zero");
                    value = std::fmod(value, divisor);
                }
                else return value;
            }
        }

        double ParseUnary()
        {
            if (Consume(L'+')) return ParseUnary();
            if (Consume(L'-')) return -ParseUnary();
            return ParsePower();
        }

        double ParsePower()
        {
            double value = ParsePrimary();
            if (Consume(L'^')) value = std::pow(value, ParseUnary());
            return value;
        }

        double ParsePrimary()
        {
            SkipWhitespace();
            double value{};
            if (Consume(L'('))
            {
                value = ParseExpression();
                if (!Consume(L')')) throw std::invalid_argument("Missing closing parenthesis");
            }
            else if (m_position < m_expression.size() &&
                     (std::iswdigit(m_expression[m_position]) || m_expression[m_position] == L'.'))
            {
                wchar_t* end{};
                value = std::wcstod(m_expression.c_str() + m_position, &end);
                if (end == m_expression.c_str() + m_position) throw std::invalid_argument("Invalid number");
                m_position = static_cast<size_t>(end - m_expression.c_str());
            }
            else
            {
                std::wstring name = ParseName();
                if (name == L"pi") return ApplyPostfix(3.14159265358979323846);
                if (name == L"e") return ApplyPostfix(2.71828182845904523536);
                if (name.empty()) throw std::invalid_argument("Expected a number");
                if (!Consume(L'(')) throw std::invalid_argument("Expected function argument");
                double argument = ParseExpression();
                if (!Consume(L')')) throw std::invalid_argument("Missing closing parenthesis");
                value = ApplyFunction(name, argument);
                return ApplyPostfix(value);
            }
            return ApplyPostfix(value);
        }

        double ApplyPostfix(double value)
        {
            while (true)
            {
                if (Consume(L'!'))
                {
                    if (value < 0.0 || value > 170.0 || std::floor(value) != value)
                        throw std::domain_error("Factorial requires an integer from 0 to 170");
                    double factorial = 1.0;
                    for (int i = 2; i <= static_cast<int>(value); ++i) factorial *= i;
                    value = factorial;
                }
                else if (Consume(L'%')) value /= 100.0;
                else return value;
            }
        }

        double ApplyFunction(std::wstring const& name, double value) const
        {
            constexpr double pi = 3.14159265358979323846;
            double radians = m_degrees ? value * pi / 180.0 : value;
            if (name == L"sin") return std::sin(radians);
            if (name == L"cos") return std::cos(radians);
            if (name == L"tan") return std::tan(radians);
            if (name == L"asin" || name == L"acos" || name == L"atan")
            {
                if (name != L"atan" && (value < -1.0 || value > 1.0))
                    throw std::domain_error("Invalid inverse trigonometric input");
                double result = name == L"asin" ? std::asin(value) :
                    name == L"acos" ? std::acos(value) : std::atan(value);
                return m_degrees ? result * 180.0 / pi : result;
            }
            if (name == L"sqrt")
            {
                if (value < 0.0) throw std::domain_error("Square root of a negative number");
                return std::sqrt(value);
            }
            if (name == L"ln")
            {
                if (value <= 0.0) throw std::domain_error("Logarithm input must be positive");
                return std::log(value);
            }
            if (name == L"log")
            {
                if (value <= 0.0) throw std::domain_error("Logarithm input must be positive");
                return std::log10(value);
            }
            if (name == L"exp") return std::exp(value);
            if (name == L"inv")
            {
                if (value == 0.0) throw std::domain_error("Division by zero");
                return 1.0 / value;
            }
            throw std::invalid_argument("Unknown function");
        }

        std::wstring ParseName()
        {
            SkipWhitespace();
            size_t start = m_position;
            while (m_position < m_expression.size() &&
                   ((m_expression[m_position] >= L'a' && m_expression[m_position] <= L'z') ||
                    (m_expression[m_position] >= L'A' && m_expression[m_position] <= L'Z')))
            {
                ++m_position;
            }
            return m_expression.substr(start, m_position - start);
        }

        bool Consume(wchar_t character)
        {
            SkipWhitespace();
            if (m_position < m_expression.size() && m_expression[m_position] == character)
            {
                ++m_position;
                return true;
            }
            return false;
        }

        bool ConsumeWord(std::wstring const& word)
        {
            SkipWhitespace();
            if (m_expression.compare(m_position, word.size(), word) == 0)
            {
                m_position += word.size();
                return true;
            }
            return false;
        }

        void SkipWhitespace()
        {
            while (m_position < m_expression.size() && std::iswspace(m_expression[m_position])) ++m_position;
        }

        std::wstring const& m_expression;
        size_t m_position{};
        bool m_degrees;
    };
}

namespace winrt::Calculator::implementation
{
    MainWindow::MainWindow()
    {
        InitializeComponent();
        UpdateDisplay();
        LayoutRoot().Focus(Microsoft::UI::Xaml::FocusState::Programmatic);
    }

    void MainWindow::LayoutRoot_KeyDown(IInspectable const&, Input::KeyRoutedEventArgs const& args)
    {
        using Windows::System::VirtualKey;
        auto key = args.Key();
        wchar_t digit{};
        bool isDigit = false;

        if (key >= VirtualKey::Number0 && key <= VirtualKey::Number9)
        {
            digit = L'0' + static_cast<wchar_t>(key) - static_cast<wchar_t>(VirtualKey::Number0);
            isDigit = true;
        }
        else if (key >= VirtualKey::NumberPad0 && key <= VirtualKey::NumberPad9)
        {
            digit = L'0' + static_cast<wchar_t>(key) - static_cast<wchar_t>(VirtualKey::NumberPad0);
            isDigit = true;
        }

        if (isDigit)
        {
            if (m_hasError || m_resultDisplayed)
            {
                m_expression.clear();
                m_hasError = false;
                m_resultDisplayed = false;
            }
            size_t end = m_expression.find_last_not_of(L" \\t");
            if (end != std::wstring::npos &&
                (m_expression[end] == L')' || m_expression[end] == L'!' || m_expression[end] == L'%' ||
                 m_expression[end] == L'e' || (end >= 1 && m_expression.compare(end - 1, 2, L"pi") == 0)))
                m_expression += L'*';
            m_expression += digit;
            UpdateDisplay();
            args.Handled(true);
            return;
        }

        wchar_t operation{};
        switch (key)
        {
        case VirtualKey::Add: operation = L'+'; break;
        case VirtualKey::Subtract: operation = L'-'; break;
        case VirtualKey::Multiply: operation = L'*'; break;
        case VirtualKey::Divide: operation = L'/'; break;
        default: break;
        }
        if (key == static_cast<VirtualKey>(VK_OEM_PLUS)) operation = L'+';
        else if (key == static_cast<VirtualKey>(VK_OEM_MINUS)) operation = L'-';
        if (operation != 0)
        {
            if (m_hasError)
            {
                m_expression.clear();
                m_hasError = false;
            }
            m_resultDisplayed = false;
            while (!m_expression.empty() && std::iswspace(m_expression.back())) m_expression.pop_back();
            if (m_expression.empty())
            {
                if (operation == L'-') m_expression = L"-";
            }
            else if (m_expression.back() == L'+' || m_expression.back() == L'-' ||
                     m_expression.back() == L'*' || m_expression.back() == L'/')
                m_expression.back() = operation;
            else
                m_expression += std::wstring{ L' ', operation, L' ' };
            UpdateDisplay();
            args.Handled(true);
            return;
        }

        auto appendFunction = [&](std::wstring const& function)
        {
            if (m_hasError)
            {
                m_expression.clear();
                m_hasError = false;
            }
            if (m_resultDisplayed)
            {
                m_expression = function + m_expression + L")";
                m_resultDisplayed = false;
                UpdateDisplay();
            }
            else
            {
                AppendToken(function);
            }
        };

        switch (key)
        {
        case VirtualKey::Enter:
            Equals_Click(nullptr, RoutedEventArgs{});
            args.Handled(true);
            break;
        case VirtualKey::Escape:
        case VirtualKey::Delete:
            Clear_Click(nullptr, RoutedEventArgs{});
            args.Handled(true);
            break;
        case VirtualKey::Back:
            Backspace_Click(nullptr, RoutedEventArgs{});
            args.Handled(true);
            break;
        case VirtualKey::Decimal:
        case VirtualKey::Separator:
            Decimal_Click(nullptr, RoutedEventArgs{});
            args.Handled(true);
            break;
        case VirtualKey::S:
            appendFunction(L"sin(");
            args.Handled(true);
            break;
        case VirtualKey::C:
            appendFunction(L"cos(");
            args.Handled(true);
            break;
        case VirtualKey::T:
            appendFunction(L"tan(");
            args.Handled(true);
            break;
        case VirtualKey::Q:
            appendFunction(L"sqrt(");
            args.Handled(true);
            break;
        case VirtualKey::A:
            appendFunction(L"asin(");
            args.Handled(true);
            break;
        case VirtualKey::O:
            appendFunction(L"acos(");
            args.Handled(true);
            break;
        case VirtualKey::Y:
            appendFunction(L"atan(");
            args.Handled(true);
            break;
        case VirtualKey::L:
            appendFunction(L"ln(");
            args.Handled(true);
            break;
        case VirtualKey::G:
            appendFunction(L"log(");
            args.Handled(true);
            break;
        case VirtualKey::E:
            appendFunction(L"exp(");
            args.Handled(true);
            break;
        case VirtualKey::P:
            if (m_resultDisplayed)
            {
                m_expression += L"*pi";
                m_resultDisplayed = false;
                UpdateDisplay();
            }
            else AppendToken(L"pi");
            args.Handled(true);
            break;
        case VirtualKey::R:
            appendFunction(L"inv(");
            args.Handled(true);
            break;
        case VirtualKey::F:
            m_expression += L'!';
            m_resultDisplayed = false;
            UpdateDisplay();
            args.Handled(true);
            break;
        case VirtualKey::D:
            AngleMode_Click(nullptr, RoutedEventArgs{});
            args.Handled(true);
            break;
        default:
            if (key == static_cast<VirtualKey>(VK_OEM_PERIOD))
            {
                Decimal_Click(nullptr, RoutedEventArgs{});
                args.Handled(true);
            }
            else if (key == static_cast<VirtualKey>(VK_OEM_4))
            {
                AppendToken(L"(");
                args.Handled(true);
            }
            else if (key == static_cast<VirtualKey>(VK_OEM_6))
            {
                AppendToken(L")");
                args.Handled(true);
            }
            break;
        }
    }

    void MainWindow::Number_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Controls::Button>();
        auto digit = unbox_value<hstring>(button.Content());
        if (m_hasError || m_resultDisplayed)
        {
            m_expression.clear();
            m_hasError = false;
            m_resultDisplayed = false;
        }
        size_t end = m_expression.find_last_not_of(L" \t");
        if (end != std::wstring::npos &&
            (m_expression[end] == L')' || m_expression[end] == L'!' || m_expression[end] == L'%' ||
             m_expression.compare(end >= 1 ? end - 1 : 0, 2, L"pi") == 0 || m_expression[end] == L'e'))
        {
            m_expression += L"*";
        }
        m_expression += digit.c_str();
        UpdateDisplay();
    }

    void MainWindow::Decimal_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_hasError || m_resultDisplayed)
        {
            m_expression.clear();
            m_hasError = false;
            m_resultDisplayed = false;
        }
        size_t end = m_expression.find_last_not_of(L" \t");
        if (end == std::wstring::npos || m_expression[end] == L'(' || m_expression[end] == L'+' ||
            m_expression[end] == L'-' || m_expression[end] == L'*' || m_expression[end] == L'/')
        {
            m_expression += L"0.";
        }
        else
        {
            size_t start = end;
            while (start > 0 && (std::iswdigit(m_expression[start - 1]) || m_expression[start - 1] == L'.')) --start;
            if (m_expression.substr(start, end - start + 1).find(L'.') == std::wstring::npos)
                m_expression += L'.';
        }
        UpdateDisplay();
    }

    void MainWindow::Operator_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Controls::Button>();
        auto label = unbox_value<hstring>(button.Content());
        wchar_t operation = label == L"\u00f7" ? L'/' : label == L"\u00d7" ? L'*' : label == L"\u2212" ? L'-' : L'+';
        if (m_hasError)
        {
            m_expression.clear();
            m_hasError = false;
        }
        if (m_resultDisplayed) m_resultDisplayed = false;
        while (!m_expression.empty() && std::iswspace(m_expression.back())) m_expression.pop_back();
        if (m_expression.empty())
        {
            if (operation == L'-') m_expression = L"-";
            else return;
        }
        else if (m_expression.back() == L'+' || m_expression.back() == L'-' ||
                 m_expression.back() == L'*' || m_expression.back() == L'/')
        {
            m_expression.back() = operation;
        }
        else
        {
            m_expression += L' ';
            m_expression += operation;
            m_expression += L' ';
        }
        UpdateDisplay();
    }

    void MainWindow::Scientific_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Controls::Button>();
        auto label = unbox_value<hstring>(button.Content());
        std::wstring token;
        bool hadResult = m_resultDisplayed;
        if (m_hasError)
        {
            m_expression.clear();
            m_hasError = false;
            hadResult = false;
        }
        if (label == L"sin" || label == L"cos" || label == L"tan" || label == L"asin" ||
            label == L"acos" || label == L"atan" || label == L"ln" || label == L"log")
            token = std::wstring(label.c_str()) + L"(";
        else if (label == L"\u221ax") token = L"sqrt(";
        else if (label == L"x\u00b2") token = L"^2";
        else if (label == L"x\u02b8") token = L"^";
        else if (label == L"x\u00b3") token = L"^3";
        else if (label == L"10\u02e3") token = L"10^(";
        else if (label == L"e\u02e3") token = L"exp(";
        else if (label == L"1/x") token = L"inv(";
        else if (label == L"n!") token = L"!";
        else if (label == L"\u03c0") token = L"pi";
        else if (label == L"e") token = L"e";
        else if (label == L"mod") token = L" mod ";
        else token = label.c_str();

        if (hadResult)
        {
            bool postfix = label == L"x\u00b2" || label == L"x\u00b3" || label == L"n!" || label == L"%";
            bool binary = label == L"x\u02b8" || label == L"mod";
            if (label == L"1/x")
            {
                m_expression = L"inv(" + m_expression + L")";
                token.clear();
            }
            else if (!postfix && !binary)
            {
                if (!token.empty() && token.back() == L'(')
                    m_expression = token + m_expression + L")";
                else
                    m_expression.clear();
                token.clear();
            }
            m_resultDisplayed = false;
        }

        if (label == L"\u03c0" || label == L"e" || label == L"(")
        {
            size_t end = m_expression.find_last_not_of(L" \t");
            if (end != std::wstring::npos &&
                (m_expression[end] == L')' || m_expression[end] == L'!' || m_expression[end] == L'%' ||
                 m_expression[end] == L'e' || (end >= 1 && m_expression.compare(end - 1, 2, L"pi") == 0)))
                m_expression += L"*";
        }
        if (token.empty()) UpdateDisplay();
        else AppendToken(token);
    }

    void MainWindow::AppendToken(std::wstring const& token)
    {
        m_expression += token;
        UpdateDisplay();
    }

    void MainWindow::Equals_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_expression.empty() || m_hasError) return;
        try
        {
            double result = EvaluateExpression(m_expression);
            ExpressionText().Text(ToDisplayExpression(m_expression) + L" =");
            m_expression = FormatNumber(result);
            m_resultDisplayed = true;
            DisplayText().Text(m_expression);
        }
        catch (std::exception const&)
        {
            m_hasError = true;
            DisplayText().Text(L"\u932f\u8aa4");
        }
    }

    void MainWindow::Clear_Click(IInspectable const&, RoutedEventArgs const&)
    {
        m_expression.clear();
        m_resultDisplayed = false;
        m_hasError = false;
        ExpressionText().Text(L"");
        DisplayText().Text(L"0");
    }

    void MainWindow::ClearEntry_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_hasError || m_resultDisplayed)
        {
            Clear_Click(nullptr, nullptr);
            return;
        }
        size_t end = m_expression.find_last_not_of(L" \t");
        if (end == std::wstring::npos)
        {
            m_expression.clear();
        }
        else
        {
            size_t start = end;
            while (start > 0 && (std::iswdigit(m_expression[start - 1]) || m_expression[start - 1] == L'.')) --start;
            m_expression.erase(start);
        }
        UpdateDisplay();
    }

    void MainWindow::Backspace_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_hasError || m_resultDisplayed)
        {
            Clear_Click(nullptr, nullptr);
            return;
        }
        if (!m_expression.empty()) m_expression.pop_back();
        UpdateDisplay();
    }

    void MainWindow::Sign_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_hasError || m_expression.empty()) return;
        size_t end = m_expression.find_last_not_of(L" \t");
        if (end == std::wstring::npos) return;
        size_t start = end;
        while (start > 0 && (std::iswdigit(m_expression[start - 1]) || m_expression[start - 1] == L'.')) --start;
        if (start == end + 1) return;
        bool hasUnaryMinus = start > 0 && m_expression[start - 1] == L'-' &&
            (start == 1 || m_expression[start - 2] == L'(' || m_expression[start - 2] == L'+' ||
             m_expression[start - 2] == L'-' || m_expression[start - 2] == L'*' || m_expression[start - 2] == L'/');
        if (hasUnaryMinus) m_expression.erase(start - 1, 1);
        else m_expression.insert(start, L"-");
        UpdateDisplay();
    }

    void MainWindow::AngleMode_Click(IInspectable const&, RoutedEventArgs const&)
    {
        m_degrees = !m_degrees;
        AngleModeButton().Content(box_value<hstring>(m_degrees ? L"DEG" : L"RAD"));
        UpdateDisplay();
    }

    void MainWindow::UpdateDisplay()
    {
        ExpressionText().Text(ToDisplayExpression(m_expression));
        if (m_expression.empty())
        {
            DisplayText().Text(L"0");
            return;
        }
        try
        {
            DisplayText().Text(FormatNumber(EvaluateExpression(m_expression)));
        }
        catch (std::exception const&)
        {
            DisplayText().Text(ToDisplayExpression(m_expression));
        }
    }

    double MainWindow::EvaluateExpression(std::wstring const& expression) const
    {
        return ExpressionParser(expression, m_degrees).Parse();
    }

    std::wstring MainWindow::FormatNumber(double value)
    {
        std::wostringstream stream;
        stream.imbue(std::locale::classic());
        stream << std::setprecision(12) << std::defaultfloat << value;
        return stream.str();
    }

    std::wstring MainWindow::ToDisplayExpression(std::wstring expression)
    {
        std::replace(expression.begin(), expression.end(), L'*', L'\u00d7');
        std::replace(expression.begin(), expression.end(), L'/', L'\u00f7');
        std::replace(expression.begin(), expression.end(), L'-', L'\u2212');
        size_t position = 0;
        while ((position = expression.find(L"pi", position)) != std::wstring::npos)
        {
            expression.replace(position, 2, L"\u03c0");
            ++position;
        }
        return expression;
    }
}
