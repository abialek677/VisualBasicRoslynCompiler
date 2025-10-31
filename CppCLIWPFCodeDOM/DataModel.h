#pragma once
#include <windows.h>

using namespace System;
using namespace System::Reflection;
using namespace System::Collections::Generic;
using namespace System::Collections::ObjectModel;
using namespace System::ComponentModel;
using namespace System::Windows::Input;
using namespace Microsoft::CodeAnalysis;
using namespace RoslynCompiler;

ref class DataModel : public INotifyPropertyChanged
{
private:
    String^ _codeText;
    ICollection<String^>^ _errorsList = gcnew ObservableCollection<String^>();
    ICollection<Member^>^ _methodsList = gcnew ObservableCollection<Member^>();
    ICollection<Member^>^ _fieldsList = gcnew ObservableCollection<Member^>();
    OutputKind selectedOutputKind = OutputKind::DynamicallyLinkedLibrary;
    ICommand^ _AddCodeCommand;
    ICommand^ _InvokeCommand;
    ICommand^ _SetFieldCommand;
    Object^ _compiledInstance;
    System::Type^ _compiledType;
    Member^ _selectedMethod;
    String^ _methodParameter;
    String^ _methodResult;
    Member^ _selectedField;
    String^ _fieldValue;
    String^ _newFieldValue;
    PropertyChangedEventHandler^ _propertyChanged;

public:
    DataModel(String^ codeText);

    virtual event PropertyChangedEventHandler^ PropertyChanged
    {
        void add(PropertyChangedEventHandler^ handler) { _propertyChanged += handler; }
        void remove(PropertyChangedEventHandler^ handler) { _propertyChanged -= handler; }
    };

protected:
    void OnPropertyChanged(String^ propertyName)
    {
        if (_propertyChanged != nullptr)
            _propertyChanged(this, gcnew PropertyChangedEventArgs(propertyName));
    }

public:
    property String^ CodeText
    {
        String^ get() { return _codeText; }
        void set(String^ value) { _codeText = value; }
    }

    property ICollection<String^>^ ErrorsList
    {
        ICollection<String^>^ get() { return _errorsList; }
        void set(ICollection<String^>^ value) { _errorsList = value; }
    }

    property ICollection<Member^>^ MethodsList
    {
        ICollection<Member^>^ get() { return _methodsList; }
        void set(ICollection<Member^>^ value) { _methodsList = value; }
    }

    property ICollection<Member^>^ FieldsList
    {
        ICollection<Member^>^ get() { return _fieldsList; }
        void set(ICollection<Member^>^ value) { _fieldsList = value; }
    }

    property OutputKind SelectedOutputKind
    {
        OutputKind get() { return selectedOutputKind; }
        void set(OutputKind value) { selectedOutputKind = value; }
    }

    property Member^ SelectedMethod
    {
        Member^ get() { return _selectedMethod; }
        void set(Member^ value)
        {
            if (_selectedMethod != value)
            {
                _selectedMethod = value;
                OnPropertyChanged("SelectedMethod");
            }
        }
    }

    property String^ MethodParameter
    {
        String^ get() { return _methodParameter; }
        void set(String^ value) { _methodParameter = value; }
    }

    property String^ MethodResult
    {
        String^ get() { return _methodResult; }
        void set(String^ value)
        {
            if (_methodResult != value)
            {
                _methodResult = value;
                OnPropertyChanged("MethodResult");
            }
        }
    }

    property Member^ SelectedField
    {
        Member^ get() { return _selectedField; }
        void set(Member^ value)
        {
            if (_selectedField != value)
            {
                _selectedField = value;
                UpdateFieldValue();
                OnPropertyChanged("SelectedField");
            }
        }
    }

    property String^ FieldValue
    {
        String^ get() { return _fieldValue; }
        void set(String^ value)
        {
            if (_fieldValue != value)
            {
                _fieldValue = value;
                OnPropertyChanged("FieldValue");
            }
        }
    }

    property String^ NewFieldValue
    {
        String^ get() { return _newFieldValue; }
        void set(String^ value)
        {
            if (_newFieldValue != value)
            {
                _newFieldValue = value;
                OnPropertyChanged("NewFieldValue");
            }
        }
    }

    property ICommand^ AddCodeCommand
    {
        ICommand^ get()
        {
            if (_AddCodeCommand == nullptr)
                _AddCodeCommand = gcnew NavigateToAddCodeCommand(this);
            return _AddCodeCommand;
        }
        void set(ICommand^ value) { _AddCodeCommand = value; }
    }

    property ICommand^ InvokeCommand
    {
        ICommand^ get();
    }

    property ICommand^ SetFieldCommand
    {
        ICommand^ get()
        {
            if (_SetFieldCommand == nullptr)
                _SetFieldCommand = gcnew SetFieldCmd(this);
            return _SetFieldCommand;
        }
    }

    void UpdateFieldValue()
    {
        if (_compiledInstance == nullptr || _compiledType == nullptr || _selectedField == nullptr)
        {
            FieldValue = "";
            return;
        }

        auto field = dynamic_cast<RoslynCompiler::Field^>(_selectedField);
        if (field == nullptr) return;

        auto fieldInfo = _compiledType->GetField(field->Name);
        if (fieldInfo != nullptr)
        {
            Object^ val = fieldInfo->GetValue(_compiledInstance);
            FieldValue = (val != nullptr) ? val->ToString() : "(null)";
        }
        else
        {
            FieldValue = "";
        }
    }

    ref class NavigateToAddCodeCommand : public ICommand
    {
    private:
        DataModel^ _viewModel;
    public:
        NavigateToAddCodeCommand(DataModel^ viewModel);
        property DataModel^ ViewModel
        {
            DataModel^ get() { return _viewModel; }
            void set(DataModel^ value) { _viewModel = value; }
        }
        virtual bool CanExecute(System::Object^ parameter) = ICommand::CanExecute;
        virtual void Execute(System::Object^ parameter) = ICommand::Execute;
        virtual event EventHandler^ CanExecuteChanged
        {
            void add(EventHandler^) {}
            void remove(EventHandler^) {}
        }
    };

    ref class InvokeMethodCommand : public ICommand
    {
    private:
        DataModel^ _viewModel;
    public:
        InvokeMethodCommand(DataModel^ viewModel);
        virtual bool CanExecute(Object^ parameter) { return true; }
        virtual void Execute(Object^ parameter);
        virtual event EventHandler^ CanExecuteChanged
        {
            void add(EventHandler^ handler) {}
            void remove(EventHandler^ handler) {}
        }
    };

    ref class SetFieldCmd : public ICommand
    {
    private:
        DataModel^ _viewModel;
    public:
        SetFieldCmd(DataModel^ viewModel) { _viewModel = viewModel; }
        virtual bool CanExecute(Object^ parameter) { return true; }
        virtual void Execute(Object^ parameter)
        {
            if (_viewModel->_compiledInstance == nullptr ||
                _viewModel->_compiledType == nullptr ||
                _viewModel->_selectedField == nullptr)
                return;

            auto field = dynamic_cast<RoslynCompiler::Field^>(_viewModel->_selectedField);
            if (field == nullptr) return;

            auto fieldInfo = _viewModel->_compiledType->GetField(field->Name);
            if (fieldInfo == nullptr) return;

            String^ newValStr = _viewModel->_newFieldValue;
            System::Type^ fieldType = fieldInfo->FieldType;
            Object^ convertedValue = nullptr;

            if (fieldType == Int32::typeid)
                convertedValue = Int32::Parse(newValStr);
            else if (fieldType == Double::typeid)
                convertedValue = Double::Parse(newValStr, System::Globalization::CultureInfo::InvariantCulture);
            else if (fieldType == Boolean::typeid)
                convertedValue = Boolean::Parse(newValStr);
            else
                convertedValue = newValStr;

            fieldInfo->SetValue(_viewModel->_compiledInstance, convertedValue);
            _viewModel->UpdateFieldValue();
        }
        virtual event EventHandler^ CanExecuteChanged
        {
            void add(EventHandler^ handler) {}
            void remove(EventHandler^ handler) {}
        }
    };
};
