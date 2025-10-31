# Dynamic Visual Basic Code Runner

A WPF desktop tool that lets you write, compile, analyze, and invoke Visual Basic code—all without leaving the app. Powered by the Roslyn compiler and a modern C++/CLI MVVM architecture, it supports real-time code editing, method/field inspection, and interactive execution with typed parameters.

## Features

- Edit and compile Visual Basic code dynamically
- Inspect detected methods and fields after compilation
- Run detected methods (with typed input parameters)
- Get method results and update field values interactively
- View compilation errors and diagnostics in real time
- Clean, maintainable MVVM design (C++/CLI backend, XAML frontend)
- Leverages Roslyn (.NET Compiler Platform) for analysis and code generation

## Technologies

- C++/CLI (MVVM ViewModel, bindings, logic)
- WPF/XAML interface for responsive UI
- .NET (Roslyn, System.Reflection, Microsoft.CodeAnalysis)
- Visual Basic code handling via Roslyn

## Usage

1. Open the application.
2. Enter Visual Basic code in the main text area.
3. Select output kind (DLL/EXE) from the combo box.
4. Click **Compile** to analyze your code.
5. Inspect listed methods and fields. Provide parameters and invoke methods; view or modify field values live.
6. Errors, results, and outputs update automatically as you interact.

## Architecture

- **ViewModel (DataModel, C++/CLI):**  
  Handles state, dispatches commands, stores results, and interacts with the Roslyn logic.
- **Frontend (XAML/WPF):**  
  All bindings and UI elements declared in XAML, using MVVM for separation of concerns.
- **Compiler Logic (C#, Roslyn):**  
  Compiles VB source, provides diagnostics, and exposes members (methods/fields) for reflection and interaction.

## Project Structure

- `DataModel.h / DataModel.cpp`: MVVM ViewModel in C++/CLI
- `mainwindow.xaml`: WPF UI
- `types.cs`: Shared member/type definitions for Roslyn reflection
- `visualBasicCompiler.cs`: Compiler and analysis logic powered by Roslyn

## Requirements

- .NET 6.0+ or .NET Framework 4.8+
- Visual Studio with Desktop Development (C++/CLI and WPF support)

## License

MIT

---

**Note:**  
This application is intended as a code education sandbox and a demonstration of Roslyn compiler integration. Exercise caution with input code to avoid untrusted or malicious scripts.
