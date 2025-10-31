#include "DataModel.h"

using namespace RoslynCompiler;
using namespace System::Reflection;
using namespace System::Globalization;

DataModel::DataModel(String^ codeText)
{
    _codeText = codeText;
    _methodParameter = "";
    _methodResult = "";
    _compiledInstance = nullptr;
    _compiledType = nullptr;
}

ICommand^ DataModel::InvokeCommand::get()
{
    if (_InvokeCommand == nullptr)
    {
        _InvokeCommand = gcnew InvokeMethodCommand(this);
    }
    return _InvokeCommand;
}

DataModel::NavigateToAddCodeCommand::NavigateToAddCodeCommand(DataModel^ viewModel)
{
    _viewModel = viewModel;
}

bool DataModel::NavigateToAddCodeCommand::CanExecute(System::Object^ parameter)
{
    return true;
}

void DataModel::NavigateToAddCodeCommand::Execute(System::Object^ parameter)
{
    _viewModel->ErrorsList->Clear();
    _viewModel->MethodsList->Clear();
    _viewModel->FieldsList->Clear();
    _viewModel->_compiledType = nullptr;
    _viewModel->_compiledInstance = nullptr;

    auto compileRes = VisualBasicCompiler::CompileAndAnalyze(
        _viewModel->CodeText,
        _viewModel->SelectedOutputKind
    );

    if (!compileRes->IsSuccessful)
    {
        for each (String ^ err in compileRes->Errors)
            _viewModel->ErrorsList->Add(err);
        return;
    }

    try
    {
        Assembly^ assembly = Assembly::Load(compileRes->AsmBytes);
        array<Type^>^ exportedTypes = assembly->GetExportedTypes();
        Type^ mainType = nullptr;

        if (exportedTypes->Length > 0)
            mainType = exportedTypes[0];
        else
        {
            array<Type^>^ allTypes = assembly->GetTypes();
            if (allTypes->Length > 0)
                mainType = allTypes[0];
        }

        if (mainType != nullptr)
        {
            _viewModel->_compiledType = mainType;
            _viewModel->_compiledInstance = Activator::CreateInstance(mainType);
        }
    }
    catch (Exception^ ex)
    {
        _viewModel->ErrorsList->Add("Instance creation error: " + ex->Message);
        _viewModel->_compiledType = nullptr;
        _viewModel->_compiledInstance = nullptr;
    }

    for each (RoslynCompiler::Member ^ m in compileRes->Members)
    {
        if (dynamic_cast<RoslynCompiler::Method^>(m) != nullptr)
            _viewModel->MethodsList->Add(m);
        else if (dynamic_cast<RoslynCompiler::Field^>(m) != nullptr)
            _viewModel->FieldsList->Add(m);
    }
}

DataModel::InvokeMethodCommand::InvokeMethodCommand(DataModel^ viewModel)
{
    _viewModel = viewModel;
}

void DataModel::InvokeMethodCommand::Execute(Object^ parameter)
{
    if (_viewModel->_selectedMethod == nullptr || _viewModel->_compiledInstance == nullptr)
        return;

    try
    {
        auto method = dynamic_cast<RoslynCompiler::Method^>(_viewModel->_selectedMethod);
        if (method == nullptr)
            return;

        auto methodInfo = _viewModel->_compiledType->GetMethod(method->Name);
        if (methodInfo == nullptr)
        {
            _viewModel->MethodResult = "Method not found";
            return;
        }

        auto methodParams = methodInfo->GetParameters();
        array<Object^>^ params = gcnew array<Object^>(methodParams->Length);

        if (methodParams->Length > 0)
        {
            array<String^>^ paramStrings = _viewModel->_methodParameter->Split(',');

            for (int i = 0; i < methodParams->Length && i < paramStrings->Length; i++)
            {
                String^ paramStr = paramStrings[i]->Trim();
                System::Type^ paramType = methodParams[i]->ParameterType;

                try
                {
                    if (paramType == Int32::typeid)
                        params[i] = Int32::Parse(paramStr);
                    else if (paramType == Double::typeid)
                        params[i] = Double::Parse(paramStr, CultureInfo::InvariantCulture);
                    else if (paramType == String::typeid)
                        params[i] = paramStr;
                    else if (paramType == Boolean::typeid)
                        params[i] = Boolean::Parse(paramStr);
                    else
                        params[i] = paramStr;
                }
                catch (Exception^)
                {
                    params[i] = paramStr;
                }
            }
        }

        Object^ result = methodInfo->Invoke(_viewModel->_compiledInstance, params);

        if (result != nullptr)
            _viewModel->MethodResult = result->ToString();
        else
            _viewModel->MethodResult = "(void/null)";
    }
    catch (Exception^ ex)
    {
        _viewModel->MethodResult = "Error: " + ex->Message;
    }
}
