using System.Reflection;
using System.Text;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.VisualBasic;

namespace RoslynCompiler
{
    public static class VisualBasicCompiler
    {
        public static CompilationDetails CompileAndAnalyze(
            string source,
            OutputKind kind = OutputKind.DynamicallyLinkedLibrary)
        {
            var result = new CompilationDetails();

            var refs = new List<MetadataReference>
            {
                MetadataReference.CreateFromFile(typeof(object).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(Console).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(File).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(Encoding).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(List<>).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(Enumerable).Assembly.Location),
                MetadataReference.CreateFromFile(typeof(Microsoft.VisualBasic.Strings).Assembly.Location),
                MetadataReference.CreateFromFile(Assembly.Load("System.Runtime").Location)
            };

            var options = new VisualBasicCompilationOptions(kind);
            var syntaxTree = VisualBasicSyntaxTree.ParseText(source);

            var compilation = VisualBasicCompilation.Create(
                "DynamicAssembly",
                [syntaxTree],
                refs,
                options
            );

            using var ms = new MemoryStream();

            var emitResult = compilation.Emit(ms);

            if (!emitResult.Success)
            {
                result.Errors.AddRange(
                    emitResult.Diagnostics
                        .Where(d => d.Severity == DiagnosticSeverity.Error)
                        .Select(d => d.ToString()));
                return result;
            }

            result.IsSuccessful = true;
            result.AsmBytes = ms.ToArray();

            try
            {
                var asm = Assembly.Load(result.AsmBytes);
                var mainType = asm.GetExportedTypes().FirstOrDefault() ?? asm.GetTypes().FirstOrDefault();

                if (mainType != null)
                {
                    foreach (var m in mainType.GetMethods(BindingFlags.Public | BindingFlags.Instance | BindingFlags.DeclaredOnly))
                    {
                        if (!m.IsSpecialName)
                        {
                            result.Members.Add(new Method
                            {
                                Name = m.Name,
                                Type = m.ReturnType.Name,
                                Parameters = m.GetParameters()
                                    .Select(p => $"{p.ParameterType.Name} {p.Name}")
                                    .ToList()
                            });
                        }
                    }
                    foreach (var f in mainType.GetFields(BindingFlags.Public | BindingFlags.Instance))
                    {
                        result.Members.Add(new Field
                        {
                            Name = f.Name,
                            Type = f.FieldType.Name
                        });
                    }
                }
            }
            catch (Exception ex)
            {
                result.Errors.Add("Reflection/Loading error: " + ex.Message);
            }

            return result;

        }
    }
}
