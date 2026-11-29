# Arrays

<pre class="reference">Arrays
Standard C# arrays work in all event bodies. No special engine class is required.
Examples:
var numbers = new[] { 10, 20, 30 };
int[] scores = new int[5]; // five slots, initially zero
numbers[1] = 25;
var first = numbers[0];
var length = numbers.Length;
Arrays use 0-based indices: first is 0, last is Length-1. Reading or writing an
invalid index raises an error. Arrays have a fixed length; create a new array
or use a C# List&lt;T&gt; when resizable storage is needed. Array.Length is read-only.
Local arrays in Game Loop are recreated whenever their declaration executes;
they do not automatically persist across events or frames.
for (var i = 0; i &lt; numbers.Length; i++) { numbers[i] += 1; }
foreach (var enemy in this.FindEntities(&quot;enemy&quot;)) {
    enemy.speed = 100;
}
foreach visits elements in order. Its loop variable cannot be reassigned, but
properties on a referenced entity can be changed. break exits; continue skips
to the next element. An empty array performs zero iterations. A null array is
not an empty array and cannot be indexed/iterated. A snapshot can also be used
with the with statement: with (enemies) { this.speed = 0; }

entityReturnArray — Entity instance arrays
entityReturnArray(string entity) -&gt; EntityScript[]
entityReturnArray(EntityScript entity) -&gt; EntityScript[]
entityReturnArray(CollisionTarget target) -&gt; EntityScript[]
Returns references to all matching live instances in this Level, in creation
order. A string is an exact Entity resource name; a reference selects that type;
this.all selects every live entity. Missing names return an empty array. Null
references/blank names raise an error; other has no collision event context yet.
Example: var enemies = this.entityReturnArray(&quot;enemy&quot;);
var total = enemies.Length;
if (total &gt; 0) { enemies[0].speed = 100; }
foreach (var enemy in enemies) { enemy.direction = 180; }
Arrays use zero-based indices and hold references to actual instances. The
snapshot does not refresh automatically; retained destroyed entries can be
checked with isDestroyed. A fresh query excludes them. Changing an array slot
does not change the Level. No instances are created or copied. Available in
Entity events; Level creation code runs before instances exist. entityCount
returns an integer; entityReturnArray returns the separate array. FindEntities
remains an older compatible lookup. with (enemies) also accepts the result.

Array functions — camelCase
Available in Entity and Level code for typed C# arrays. Generic T is inferred
from the array; users do not normally write &lt;T&gt;. Numeric, string and Entity
reference arrays work, except sorting requires comparable element types.
All indices are 0-based; null arrays and invalid indices raise an error.
arrayLength&lt;T&gt;(T[] array): Number of elements; returns int.
arrayGet&lt;T&gt;(T[] array, int index): Return the element at a zero-based index.
arraySet&lt;T&gt;(T[] array, int index, T value): Change an existing slot in place; returns nothing.
arrayAdd&lt;T&gt;(T[] array, T value): Return a new array with value appended.
arrayInsert&lt;T&gt;(T[] array, int index, T value): Return a new array with value inserted before index; Length appends.
arrayRemove&lt;T&gt;(T[] array, T value): Return a new array with the first matching value removed.
arrayRemoveAt&lt;T&gt;(T[] array, int index): Return a new array with the indexed slot removed.
arrayContains&lt;T&gt;(T[] array, T value): Whether a matching value exists; returns bool.
arrayIndexOf&lt;T&gt;(T[] array, T value): First matching index; -1 when missing.
arrayCopy&lt;T&gt;(T[] array): Return a shallow copy of the array.
arrayReverse&lt;T&gt;(T[] array): Return a copy in reverse order.
arraySort&lt;T&gt;(T[] array): Return a sorted copy, ascending. Numbers or other comparable values; strings use ordinal order.
arrayShuffle&lt;T&gt;(T[] array): Return a randomly shuffled copy.
arrayClear&lt;T&gt;(T[] array): Return an empty array of the same element type.
arrayResize&lt;T&gt;(T[] array, int length): Return a copy at the new length; added slots have default values.
Examples:
var numbers = new[] { 10, 20, 30 };
numbers = this.arrayAdd(numbers, 40);
this.arraySet(numbers, 0, 5);
var first = this.arrayGet(numbers, 0);
numbers = this.arrayRemoveAt(numbers, 1);
var total = this.arrayLength(numbers);
var sorted = this.arraySort(numbers);
var enemies = this.entityReturnArray(&quot;enemy&quot;);
if (this.arrayLength(enemies) &gt; 0) { this.arrayGet(enemies, 0).speed = 100; }
Except arraySet, functions do not change the input array: assign their result
when you want to keep the changed size/order. arrayClear returns a zero-length
array; it does not reset every existing slot. arrayResize preserves the first
min(oldLength,newLength) elements; added int slots are 0 and reference slots null.
Insertion permits index Length; reads/writes/removals do not. Remove with no
match returns an unchanged copy; Remove deletes only the first duplicate.
Searching uses normal C# equality (Entity instances compare by reference).
IndexOf returns -1 for no match, unlike stringPos&#x27;s 0. Copies, sorting, reversing,
resizing and shuffling are shallow: Entity references still point to the same
instances. Sorting Entity arrays by a custom property is not supported by this
helper; use normal C# LINQ/comparers. String sorting is case-sensitive ordinal,
independent of system culture. Shuffling uses Fisher-Yates and may produce the
original order. Large allocations follow normal .NET limits. There is no automatic
spawning/destruction when adding/removing an Entity reference in an array.

Array properties: .count, .first, .last
Read-only properties on arrays in BlastGFX scripts (using BlastGFX namespace).
.count -&gt; int returns the number of elements. .first -&gt; T returns element 0; .last -&gt; T returns
element Length-1. These are values, not indices. Empty arrays have count 0;
first/last on an empty array raise InvalidOperationException, so check count.
Null arrays raise ArgumentNullException. Properties do not change the array.
Example:
var enemies = this.entityReturnArray(&quot;enemy&quot;);
if (enemies.count &gt; 0) { enemies.first.speed = 100; }
var total = enemies.count;
Implemented using C# 14 extension properties; full scripts need using BlastGFX.
Entity elements remain live references. Count includes every slot, including
null or destroyed entries retained in an older snapshot. Refresh the entity array
for the latest set of live instances. Standard .Length still works.

Numeric array extremes
.high -&gt; T returns the highest numeric element; .low -&gt; T returns the lowest.
Available on numeric arrays (int[], float[], double[], decimal[], etc.). These
are values, not indices. Example: var numbers = new[] { 5, 12, -3 };
var highest = numbers.high; // 12
var lowest = numbers.low; // -3
No sorting or mutation occurs. The result preserves the element&#x27;s numeric type.
An empty array raises InvalidOperationException; a null array raises an error.
Check numbers.count &gt; 0 first. Non-numeric Entity/string arrays do not expose
these properties. Floating-point NaN ordering follows the numeric comparer.

Numeric array .total
.total -&gt; T sums the numeric values, preserving the array element type. It does
not count them: use .count for that. Example: new[] { 5, 12, -3 }.total is 14.
Empty numeric arrays return zero; null arrays raise an error. Integer/decimal
overflow raises OverflowException. Floating-point totals may accumulate rounding
error or become infinity/NaN. It does not mutate the array. Entity/string arrays
do not expose .total. .first/.last/.high/.low still require nonempty arrays.

Array ordering
arrayOrderAscending&lt;T&gt;(T[] array) -&gt; T[]: sorted copy, lowest to highest.
arrayOrderDescending&lt;T&gt;(T[] array) -&gt; T[]: sorted copy, highest to lowest.
Example: numbers = this.arrayOrderAscending(numbers);
Example: numbers = this.arrayOrderDescending(numbers);
Both preserve the input array, duplicates, length and element type. Comparable
values such as numbers and strings work; string order is case-sensitive ordinal.
Empty arrays return empty copies. Null arrays raise an error. Entity references
cannot be ordered directly by these helpers; no property key is implied.
arraySort remains a compatible ascending-order function.

Additional array queries
All functions work in Entity and Level code, use camelCase, and leave the source
array unchanged. Copies are shallow: Entity objects retain reference identity.
Indices are zero-based. Null arrays or null callback arguments raise an error.
.average -&gt; double: mean of numeric values. Empty arrays raise an error; check
.count &gt; 0. Values convert to double; decimal/large-integer precision can be lost.
The weighted mean avoids summing finite double values into an intermediate
infinity. NaN/infinite inputs follow floating-point behavior. No array mutation.
Example: var average = new[] { 5, 12, -3 }.average;
arrayMinIndex(T[] array): Index of the lowest numeric value; first tie wins; -1 for empty.
arrayMaxIndex(T[] array): Index of the highest numeric value; first tie wins; -1 for empty.
arrayUnique(T[] array): Return a copy without duplicates, keeping first-occurrence order.
arraySlice(T[] array, int start, int count): Copy a section from a zero-based start; count is shortened at the end.
arrayJoin(T[] first, T[] second): Return one new array with both arrays joined in order.
arrayFind(T[] array, Func&lt;T,bool&gt; condition): Return the first matching value, or default(T) when missing.
arrayFilter(T[] array, Func&lt;T,bool&gt; condition): Return all values matching the condition in their original order.
arrayAny(T[] array, Func&lt;T,bool&gt; condition): True if any value matches; false for empty.
arrayAll(T[] array, Func&lt;T,bool&gt; condition): True if every value matches; true for empty.
arrayOrderBy(T[] array, Func&lt;T,TKey&gt; property, bool ascending = true): Stable ordered copy using a property/calculated key. Set ascending false to reverse.
arrayOrderBy&lt;T&gt;(T[] array, string property, bool ascending = true) -&gt; T[]:
Stable ordering by a readable public property/field named with a string. Names
are exact and case-sensitive, with no nested property paths. Example:
var bySpeed = this.arrayOrderBy(enemies, &quot;speed&quot;);
var fastestFirst = this.arrayOrderBy(enemies, &quot;speed&quot;, false);
A null element, missing member, getter error or incomparable key values raises
an error. Empty arrays return an empty copy without accessing a property. The
selector version supports computed keys and typed fields:
var nearestFirst = this.arrayOrderBy(enemies,
    enemy =&gt; this.PointDistance(this.x, this.y, enemy.x, enemy.y));
String keys use case-sensitive ordinal order. Equal keys keep their input order
in both ascending and descending modes. Numeric keys must be mutually comparable
(same numeric type for the named-property version). Key selectors run once per
element while sorting. Do not modify the array from a callback.
Examples of conditions (C# lambda expressions, no function declaration needed):
var fast = this.arrayFilter(enemies, enemy =&gt; enemy.speed &gt; 100);
var firstFast = this.arrayFind(enemies, enemy =&gt; enemy.speed &gt; 100);
var anyFast = this.arrayAny(enemies, enemy =&gt; enemy.speed &gt; 100);
var allFast = this.arrayAll(enemies, enemy =&gt; enemy.speed &gt; 100);
Find/Any/All stop once the answer is determined; Filter evaluates every element.
Find returns null for a missing reference and default(T), such as 0, for a missing
value-type result. Use Any first when the default value could also be a valid
match. All on an empty array is true; Any is false. Callback errors propagate.
Unique uses default C# equality, including reference equality for Entities. Slice
allows start from 0 through Length; negative count/start or start beyond Length
raises an error. A request longer than the remaining values is shortened. A slice
starting at Length is empty. Join accepts two arrays of the same element type.
MinIndex/MaxIndex work on numeric arrays and return the first tied index, or -1
for empty. NaN ordering follows the numeric comparer used by .high/.low.</pre>
