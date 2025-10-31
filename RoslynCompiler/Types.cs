namespace RoslynCompiler
{

    public abstract class Member
    {
        public string Name { get; set; } = string.Empty;
        public string Type { get; set; } = string.Empty;
    }

    public class Method : Member
    {
        public List<string> Parameters { get; set; } = [];

        public override string ToString()
        {
            if (Parameters == null || Parameters.Count == 0)
            {
                return $"{Name}() As {Type}";
            }

            var paramString = string.Join(", ", Parameters);
            return $"{Name}({paramString}) As {Type}";
        }
    }

    public class Field : Member
    {
        public override string ToString()
        {
            return $"{Name} As {Type}";
        }
    }

    public class CompilationDetails
    {
        public bool IsSuccessful { get; set; } = false;
        public List<string> Errors { get; set; } = [];
        public byte[] AsmBytes { get; set; } = [];

        public List<Member> Members { get; set; } = [];
    }
}
