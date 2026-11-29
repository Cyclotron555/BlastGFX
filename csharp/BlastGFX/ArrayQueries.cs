using System.Numerics;
using System.Reflection;
namespace BlastGFX;
public abstract partial class ArrayCommands
{
    private static int ExtremeIndex<T>(T[] array,bool highest) where T:INumber<T> {
        RequireArray(array);if(array.Length==0)return -1;int best=0;
        for(int i=1;i<array.Length;i++)if(highest?array[i].CompareTo(array[best])>0:array[i].CompareTo(array[best])<0)best=i;
        return best;
    }
    public int arrayMinIndex<T>(T[] array) where T:INumber<T> => ExtremeIndex(array,false);
    public int arrayMaxIndex<T>(T[] array) where T:INumber<T> => ExtremeIndex(array,true);
    public T[] arrayUnique<T>(T[] array)=>RequireArray(array).Distinct().ToArray();
    public T[] arraySlice<T>(T[] array,int start,int count){ArrayIndex(array,start,true);if(count<0)throw new ArgumentOutOfRangeException(nameof(count));int length=Math.Min(count,array.Length-start);var result=new T[length];Array.Copy(array,start,result,0,length);return result;}
    public T[] arrayJoin<T>(T[] first,T[] second){RequireArray(first);RequireArray(second);var result=new T[checked(first.Length+second.Length)];Array.Copy(first,result,first.Length);Array.Copy(second,0,result,first.Length,second.Length);return result;}
    public T? arrayFind<T>(T[] array,Func<T,bool> condition){RequireArray(array);ArgumentNullException.ThrowIfNull(condition);return Array.Find(array,element=>condition(element));}
    public T[] arrayFilter<T>(T[] array,Func<T,bool> condition){RequireArray(array);ArgumentNullException.ThrowIfNull(condition);return array.Where(condition).ToArray();}
    public bool arrayAny<T>(T[] array,Func<T,bool> condition){RequireArray(array);ArgumentNullException.ThrowIfNull(condition);return array.Any(condition);}
    public bool arrayAll<T>(T[] array,Func<T,bool> condition){RequireArray(array);ArgumentNullException.ThrowIfNull(condition);return array.All(condition);}
    private static IComparer<TKey> OrderComparer<TKey>()=>typeof(TKey)==typeof(string)?(IComparer<TKey>)(object)StringComparer.Ordinal:Comparer<TKey>.Default;
    public T[] arrayOrderBy<T,TKey>(T[] array,Func<T,TKey> property,bool ascending=true){RequireArray(array);ArgumentNullException.ThrowIfNull(property);return ascending?array.OrderBy(property,OrderComparer<TKey>()).ToArray():array.OrderByDescending(property,OrderComparer<TKey>()).ToArray();}
    public T[] arrayOrderBy<T>(T[] array,string property,bool ascending=true){
        RequireArray(array);ArgumentException.ThrowIfNullOrWhiteSpace(property);
        object? Read(T element){
            if(element is null)throw new ArgumentException("Cannot read a property from a null array element.",nameof(array));
            var type=element.GetType();var member=type.GetProperty(property,BindingFlags.Instance|BindingFlags.Public);
            if(member is not null&&member.GetIndexParameters().Length==0&&member.GetMethod?.IsPublic==true)return member.GetValue(element);
            var field=type.GetField(property,BindingFlags.Instance|BindingFlags.Public);if(field is not null)return field.GetValue(element);
            throw new ArgumentException($"No readable public property or field '{property}' on {type.Name}.",nameof(property));
        }
        var comparer=Comparer<object?>.Create((left,right)=>left is string l&&right is string r?StringComparer.Ordinal.Compare(l,r):Comparer<object?>.Default.Compare(left,right));
        return ascending?array.OrderBy(Read,comparer).ToArray():array.OrderByDescending(Read,comparer).ToArray();
    }
}
