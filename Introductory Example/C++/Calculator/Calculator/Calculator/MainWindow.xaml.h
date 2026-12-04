#pragma once

#include "MainWindow.g.h"
#include <string>

namespace winrt::Calculator::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        void Number_Click(winrt::Windows::Foundation::IInspectable const& sender,
                          Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Decimal_Click(winrt::Windows::Foundation::IInspectable const& sender,
                           Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Operator_Click(winrt::Windows::Foundation::IInspectable const& sender,
                            Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Scientific_Click(winrt::Windows::Foundation::IInspectable const& sender,
                              Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Equals_Click(winrt::Windows::Foundation::IInspectable const& sender,
                          Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Clear_Click(winrt::Windows::Foundation::IInspectable const& sender,
                         Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void ClearEntry_Click(winrt::Windows::Foundation::IInspectable const& sender,
                              Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Backspace_Click(winrt::Windows::Foundation::IInspectable const& sender,
                             Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void Sign_Click(winrt::Windows::Foundation::IInspectable const& sender,
                        Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void AngleMode_Click(winrt::Windows::Foundation::IInspectable const& sender,
                             Microsoft::UI::Xaml::RoutedEventArgs const& args);
        void LayoutRoot_KeyDown(winrt::Windows::Foundation::IInspectable const& sender,
                                Microsoft::UI::Xaml::Input::KeyRoutedEventArgs const& args);

    private:
        void AppendToken(std::wstring const& token);
        void UpdateDisplay();
        double EvaluateExpression(std::wstring const& expression) const;
        static std::wstring FormatNumber(double value);
        static std::wstring ToDisplayExpression(std::wstring expression);

        std::wstring m_expression;
        bool m_degrees{ true };
        bool m_resultDisplayed{ false };
        bool m_hasError{ false };
    };
}

namespace winrt::Calculator::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}

