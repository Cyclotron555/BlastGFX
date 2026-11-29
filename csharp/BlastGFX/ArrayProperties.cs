namespace BlastGFX;
public static class ArrayProperties
{
    private static T Extreme<T>(T[] values,bool highest) where T:System.Numerics.INumber<T> {
        ArgumentNullException.ThrowIfNull(values);if(values.Length==0)throw new InvalidOperationException("The array is empty.");
        T result=values[0];for(int i=1;i<values.Length;i++)if(highest?values[i].CompareTo(result)>0:values[i].CompareTo(result)<0)result=values[i];return result;
    }
    extension<T>(T[] values) where T:System.Numerics.INumber<T>
    {
        public T total { get {ArgumentNullException.ThrowIfNull(values);T sum=T.Zero;foreach(var value in values)sum=checked(sum+value);return sum;} }
        public double average {
            get {ArgumentNullException.ThrowIfNull(values);if(values.Length==0)throw new InvalidOperationException("The array is empty.");double mean=0;for(int i=0;i<values.Length;i++){double n=i+1d;mean=mean*(i/n)+double.CreateChecked(values[i])/n;}return mean;}
        }
        public T high => Extreme(values,true);
        public T low => Extreme(values,false);
    }
    extension<T>(T[] values)
    {
        public int count => values?.Length ?? throw new ArgumentNullException(nameof(values));
        public T first => values is null ? throw new ArgumentNullException(nameof(values)) : values.Length==0 ? throw new InvalidOperationException("The array is empty.") : values[0];
        public T last => values is null ? throw new ArgumentNullException(nameof(values)) : values.Length==0 ? throw new InvalidOperationException("The array is empty.") : values[^1];
    }
}
