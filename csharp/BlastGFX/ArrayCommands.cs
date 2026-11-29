namespace BlastGFX;
public abstract partial class ArrayCommands
{
    private static T[] RequireArray<T>(T[] array){ArgumentNullException.ThrowIfNull(array);return array;}
    private static int ArrayIndex<T>(T[] array,int index,bool insert=false){RequireArray(array);if(index<0||index>array.Length||(index==array.Length&&!insert))throw new ArgumentOutOfRangeException(nameof(index));return index;}
    public int arrayLength<T>(T[] array)=>RequireArray(array).Length;
    public T arrayGet<T>(T[] array,int index)=>array[ArrayIndex(array,index)];
    public void arraySet<T>(T[] array,int index,T value)=>array[ArrayIndex(array,index)]=value;
    public T[] arrayAdd<T>(T[] array,T value)=>arrayInsert(array,RequireArray(array).Length,value);
    public T[] arrayInsert<T>(T[] array,int index,T value){ArrayIndex(array,index,true);var result=new T[checked(array.Length+1)];Array.Copy(array,0,result,0,index);result[index]=value;Array.Copy(array,index,result,index+1,array.Length-index);return result;}
    public T[] arrayRemoveAt<T>(T[] array,int index){ArrayIndex(array,index);var result=new T[array.Length-1];Array.Copy(array,0,result,0,index);Array.Copy(array,index+1,result,index,array.Length-index-1);return result;}
    public T[] arrayRemove<T>(T[] array,T value){int index=arrayIndexOf(array,value);return index<0?arrayCopy(array):arrayRemoveAt(array,index);}
    public bool arrayContains<T>(T[] array,T value)=>arrayIndexOf(array,value)>=0;
    public int arrayIndexOf<T>(T[] array,T value)=>Array.IndexOf(RequireArray(array),value);
    public T[] arrayCopy<T>(T[] array)=>(T[])RequireArray(array).Clone();
    public T[] arrayReverse<T>(T[] array){var result=arrayCopy(array);Array.Reverse(result);return result;}
    public T[] arraySort<T>(T[] array) where T:IComparable<T>{var result=arrayCopy(array);IComparer<T> comparer=typeof(T)==typeof(string)?(IComparer<T>)(object)StringComparer.Ordinal:Comparer<T>.Default;Array.Sort(result,comparer);return result;}
    public T[] arrayOrderAscending<T>(T[] array) where T:IComparable<T> => arraySort(array);
    public T[] arrayOrderDescending<T>(T[] array) where T:IComparable<T> {var result=arraySort(array);Array.Reverse(result);return result;}
    public T[] arrayShuffle<T>(T[] array){var result=arrayCopy(array);for(int i=result.Length-1;i>0;i--){int j=System.Random.Shared.Next(i+1);(result[i],result[j])=(result[j],result[i]);}return result;}
    public T[] arrayClear<T>(T[] array){RequireArray(array);return Array.Empty<T>();}
    public T[] arrayResize<T>(T[] array,int length){RequireArray(array);if(length<0)throw new ArgumentOutOfRangeException(nameof(length));var result=new T[length];Array.Copy(array,result,Math.Min(array.Length,length));return result;}
}
