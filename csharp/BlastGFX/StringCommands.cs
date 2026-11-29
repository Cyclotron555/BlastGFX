using System.Text;
namespace BlastGFX;
public abstract partial class ValueCommands
{
    private static int TextIndex(int index) => index>=1 ? index-1 : throw new ArgumentOutOfRangeException(nameof(index),"String positions start at 1.");
    private static void TextCount(int count) { if(count<0)throw new ArgumentOutOfRangeException(nameof(count)); }
    public int stringPos(string substring,string text) {
        ArgumentNullException.ThrowIfNull(substring);ArgumentNullException.ThrowIfNull(text);
        return substring.Length==0?0:text.IndexOf(substring,StringComparison.Ordinal)+1;
    }
    public string stringCopy(string text,int index,int count) {
        ArgumentNullException.ThrowIfNull(text);int start=TextIndex(index);TextCount(count);
        return start>=text.Length?"":text.Substring(start,Math.Min(count,text.Length-start));
    }
    public string stringCharAt(string text,int index) => stringCopy(text,index,1);
    public string stringDelete(string text,int index,int count) {
        ArgumentNullException.ThrowIfNull(text);int start=TextIndex(index);TextCount(count);
        return start>=text.Length?text:text.Remove(start,Math.Min(count,text.Length-start));
    }
    public string stringInsert(string substring,string text,int index) {
        ArgumentNullException.ThrowIfNull(substring);ArgumentNullException.ThrowIfNull(text);
        return text.Insert(Math.Min(TextIndex(index),text.Length),substring);
    }
    public string stringReplace(string text,string substring,string replacement) {
        ArgumentNullException.ThrowIfNull(text);ArgumentNullException.ThrowIfNull(substring);ArgumentNullException.ThrowIfNull(replacement);
        if(substring.Length==0)return text;int start=text.IndexOf(substring,StringComparison.Ordinal);
        return start<0?text:text.Remove(start,substring.Length).Insert(start,replacement);
    }
    public string stringReplaceAll(string text,string substring,string replacement) {
        ArgumentNullException.ThrowIfNull(text);ArgumentNullException.ThrowIfNull(substring);ArgumentNullException.ThrowIfNull(replacement);
        return substring.Length==0?text:text.Replace(substring,replacement,StringComparison.Ordinal);
    }
    public int stringCount(string substring,string text) {
        ArgumentNullException.ThrowIfNull(substring);ArgumentNullException.ThrowIfNull(text);
        if(substring.Length==0)return 0;int count=0,start=0;
        while((start=text.IndexOf(substring,start,StringComparison.Ordinal))>=0){count++;start+=substring.Length;}
        return count;
    }
    public string stringLower(string text) {ArgumentNullException.ThrowIfNull(text);return text.ToLowerInvariant();}
    public string stringUpper(string text) {ArgumentNullException.ThrowIfNull(text);return text.ToUpperInvariant();}
    public string stringRepeat(string text,int count) {
        ArgumentNullException.ThrowIfNull(text);TextCount(count);
        long length=(long)text.Length*count;if(length>16777216)throw new ArgumentOutOfRangeException(nameof(count),"Repeated text is limited to 16,777,216 UTF-16 units.");
        if(length==0)return "";var result=new StringBuilder((int)length);for(int i=0;i<count;i++)result.Append(text);return result.ToString();
    }
    private static string FilterText(string text,bool letters,bool digits) {
        ArgumentNullException.ThrowIfNull(text);var result=new StringBuilder();
        foreach(var rune in text.EnumerateRunes())if((letters&&Rune.IsLetter(rune))||(digits&&Rune.IsDigit(rune)))result.Append(rune.ToString());
        return result.ToString();
    }
    public string stringLetters(string text)=>FilterText(text,true,false);
    public string stringDigits(string text)=>FilterText(text,false,true);
    public string stringLettersDigits(string text)=>FilterText(text,true,true);
}
