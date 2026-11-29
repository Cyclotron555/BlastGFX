# Math, strings and dates

<pre class="reference">Math commands
Available in Entity events and Level creation code, including this.Command(...).
All inputs use double; all results use double except Sign, which returns int.
Integer and float inputs convert to double. Round/Floor/Ceil return whole-valued
doubles, not int. Assign a result with var; use (float) when assigning to a float
property, e.g. this.SpeedX = (float)this.Abs(this.SpeedX);
Abs(double x) -&gt; double: Absolute value.
Sign(double x) -&gt; int: Returns -1, 0 or 1; NaN raises an error.
Round(double x) -&gt; double: Nearest whole number; exact halves round to even.
Floor(double x) -&gt; double: Round down toward negative infinity.
Ceil(double x) -&gt; double: Round up toward positive infinity.
Frac(double x) -&gt; double: Fractional part, preserving the sign: Frac(-2.75) = -0.75.
Sqrt(double x) -&gt; double: Square root; negative inputs return NaN.
Sqr(double x) -&gt; double: Square: x multiplied by itself.
Power(double x, double n) -&gt; double: x raised to power n.
Exp(double x) -&gt; double: e raised to power x.
Ln(double x) -&gt; double: Natural logarithm, base e.
Log2(double x) -&gt; double: Base-2 logarithm.
Log10(double x) -&gt; double: Base-10 logarithm.
LogN(double n, double x) -&gt; double: Logarithm of x in base n; base comes first.
Sin(double x) -&gt; double: Sine; input in radians.
Cos(double x) -&gt; double: Cosine; input in radians.
Tan(double x) -&gt; double: Tangent; input in radians.
ArcSin(double x) -&gt; double: Inverse sine, radians; input must be from -1 through 1.
ArcCos(double x) -&gt; double: Inverse cosine, radians; input must be from -1 through 1.
ArcTan(double x) -&gt; double: Inverse tangent, radians.
ArcTan2(double y, double x) -&gt; double: Quadrant-aware angle in radians; y comes first.
DegToRad(double x) -&gt; double: Convert degrees to radians.
RadToDeg(double x) -&gt; double: Convert radians to degrees.
Examples:
var distance = this.Sqrt(this.Sqr(3) + this.Sqr(4)); // 5
var radians = this.DegToRad(90); var wave = this.Sin(radians); // 1
var angle = this.RadToDeg(this.ArcTan2(-1, 0)); // -90
var logarithm = this.LogN(2, 8); // 3
These are numeric functions with no units except the angle conversions. They do
not move entities. ArcTan2 uses mathematical x/y coordinates; screen Y increases
downward, whereas movement Direction increases toward up. For a movement heading
use DirectionTo, or invert the y difference when using ArcTan2.
Round uses midpoint-to-even: Round(2.5)=2, Round(3.5)=4, Round(-2.5)=-2.
Frac subtracts the truncated integer part, so negative fractions remain negative.
Standard .NET floating-point behavior applies: unsupported real domains yield
NaN, overflow may yield infinity, and logarithms of zero yield negative infinity.
For real logs use x&gt;0, and for LogN use n&gt;0 and n!=1. ArcSin/ArcCos outside [-1,1]
yield NaN. Sign(NaN) raises an error. Floating-point trig has rounding error, and
Tan near odd multiples of pi/2 is unstable. ArcTan2(0,0) follows .NET behavior;
it does not define a useful direction. These commands are pure calculations and
do not accept or return entity references. All names are case-sensitive.

PointDistance(double x1, double y1, double x2, double y2) -&gt; double
Returns straight-line Euclidean distance between two 2D points. Argument order
is start X, start Y, end X, end Y. Level coordinates give a result in pixels.
Example: var distance = this.PointDistance(0, 0, 3, 4); // 5
Available in Entity and Level code. Negative coordinates work and identical
points return zero. Uses a hypot calculation to avoid unnecessary intermediate
square overflow. Extremely large coordinate differences may still overflow;
NaN/infinite inputs follow standard floating-point behavior. Unlike DistanceTo,
neither point is implicitly this entity&#x27;s position. Does not move anything.

Text and number conversions
Available in Entity and Level code, with this.Chr(...), this.Real(...), etc.
Chr(int value) -&gt; string: returns the single ASCII character with code value.
Example: var letter = this.Chr(65); // &quot;A&quot;. Valid codes are 0 through 127, including
control characters; other codes raise an error. No extended-ASCII code page or
Unicode code-point conversion is implied.
Ord(string text) -&gt; int: returns the ASCII code of the first character.
Example: var code = this.Ord(&quot;Apple&quot;); // 65. Remaining characters are ignored.
Null/empty text or a non-ASCII first character raises an error.
Real(string text) -&gt; double: parses a finite real number using an invariant
format: decimal dot, optional sign, whitespace around the number, and exponent.
Example: var number = this.Real(&quot;-1.25e2&quot;); // -125. Thousands separators,
decimal commas, invalid text and NaN/infinity are rejected. Null raises an error.
String(double value) -&gt; string: finite number to fixed-format text. Whole values
have no decimal places; otherwise exactly two, rounding to nearest with ties to
even (subject to the input&#x27;s binary floating-point representation).
Example: var text = this.String(12); // &quot;12&quot;
Example: var text = this.String(12.5); // &quot;12.50&quot;
A fractional value that rounds to a whole number still keeps two places.
StringFormat(double value, int total, int decimals) -&gt; string: format to exactly
decimals decimal places, then pad on the left with spaces to at least total
characters. The sign and decimal dot count toward total. Longer values are never
truncated. Example: this.StringFormat(12.5, 8, 2) returns &quot;   12.50&quot;.
Width total accepts 0..4096; decimals accepts 0..99; invalid values raise an
error. Rounding follows .NET fixed-point formatting with midpoint-to-even. Neither
formatting command uses grouping separators or scientific notation. Both reject
non-finite numbers. All conversions use the decimal dot regardless of OS locale.
These commands return values and do not modify their arguments or an entity.

String commands — camelCase spelling
Available in Entity and Level code; all names are case-sensitive. Positions start
at 1; stringPos uses 0 for no match. Search is case-sensitive ordinal. Index/count
use .NET UTF-16 units: a supplementary Unicode character occupies two positions.
Indices below 1 and negative counts raise an error; null inputs raise an error.
stringPos(string substring, string text) -&gt; int: First match position, starting at 1; 0 when missing.
stringCopy(string text, int index, int count) -&gt; string: Copy up to count characters, beginning at 1-based index.
stringCharAt(string text, int index) -&gt; string: Character at a 1-based position, or empty text past the end.
stringDelete(string text, int index, int count) -&gt; string: Return text with up to count characters removed.
stringInsert(string substring, string text, int index) -&gt; string: Insert substring before a 1-based position; positions past the end append.
stringReplace(string text, string substring, string replacement) -&gt; string: Replace the first occurrence only.
stringReplaceAll(string text, string substring, string replacement) -&gt; string: Replace every non-overlapping occurrence.
stringCount(string substring, string text) -&gt; int: Count non-overlapping occurrences.
stringLower(string text) -&gt; string: Lowercase copy using invariant case rules.
stringUpper(string text) -&gt; string: Uppercase copy using invariant case rules.
stringRepeat(string text, int count) -&gt; string: Repeat text count times.
stringLetters(string text) -&gt; string: Keep Unicode letters only.
stringDigits(string text) -&gt; string: Keep Unicode decimal digits only.
stringLettersDigits(string text) -&gt; string: Keep Unicode letters and decimal digits only.
Example: var position = this.stringPos(&quot;cat&quot;, &quot;a cat&quot;); // 3
Example: var piece = this.stringCopy(&quot;BlastGFX&quot;, 6, 3); // &quot;GFX&quot;
Example: var text = this.stringReplace(&quot;red red&quot;, &quot;red&quot;, &quot;blue&quot;); // &quot;blue red&quot;
Copy ranges extending past the end are shortened; copying or character lookup
starting after the end returns empty text. Delete ranges extending past the end
are shortened; a start after the end leaves text unchanged. Insert uses positions
1..length+1; larger positions append. Counts of zero copy/delete/repeat nothing.
An empty search substring yields position/count 0 and leaves replacement text
unchanged. Counts and replacements do not overlap: stringCount(&quot;aa&quot;, &quot;aaa&quot;)=1.
Case conversion is independent of system language. Letter/digit filters support
Unicode code points, preserve their order, and discard punctuation and spaces;
combining marks are not letters and are removed. Repeat output is limited to
16,777,216 UTF-16 units; larger requests raise an error. All commands return new
values without changing their arguments or entity properties. The spelling
stringLettersDigits is used for the combined letters-and-digits filter.

Date/time commands — camelCase
Available in Entity and Level code. Dates are C# DateTime values (use var), not
GameMaker serial numbers. Calendar range is years 1..9999, Gregorian calendar.
Current values use the runtime computer&#x27;s local wall clock with DateTimeKind
Unspecified; they are not UTC instants. Created dates have no time-zone offset.
A time-only value is anchored to 0001-01-01, since DateTime has no zero-date.
Do not interpret that anchor as a gameplay date. Daylight-saving/offset conversion
is not performed. Spans subtract wall-clock values, not timezone-aware instants.
dateCurrentDatetime() -&gt; DateTime: Current local date and time.
dateCurrentDate() -&gt; DateTime: Current local date, at midnight.
dateCurrentTime() -&gt; DateTime: Current local time, anchored to 0001-01-01.
dateCreateDatetime(int year, int month, int day, int hour, int minute, int second) -&gt; DateTime: Create a local wall-clock date and time.
dateCreateDate(int year, int month, int day) -&gt; DateTime: Create a date at midnight.
dateCreateTime(int hour, int minute, int second) -&gt; DateTime: Create a time anchored to 0001-01-01.
dateValidDatetime(int year, int month, int day, int hour, int minute, int second) -&gt; bool: Whether all supplied date/time components are valid.
dateValidDate(int year, int month, int day) -&gt; bool: Whether the supplied date is valid.
dateValidTime(int hour, int minute, int second) -&gt; bool: Whether the supplied time is valid.
dateIncYear(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer year count; negative amounts go backward.
dateIncMonth(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer month count; negative amounts go backward.
dateIncWeek(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer week count; negative amounts go backward.
dateIncDay(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer day count; negative amounts go backward.
dateIncHour(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer hour count; negative amounts go backward.
dateIncMinute(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer minute count; negative amounts go backward.
dateIncSecond(DateTime date, int amount) -&gt; DateTime: Return a new date shifted by the given integer second count; negative amounts go backward.
dateGetYear(DateTime date) -&gt; int: Calendar year.
dateGetMonth(DateTime date) -&gt; int: Month, 1 through 12.
dateGetWeek(DateTime date) -&gt; int: ISO week, 1 through 53; use ISO rules at year boundaries.
dateGetDay(DateTime date) -&gt; int: Day of month, starting at 1.
dateGetHour(DateTime date) -&gt; int: Hour, 0 through 23.
dateGetMinute(DateTime date) -&gt; int: Minute, 0 through 59.
dateGetSecond(DateTime date) -&gt; int: Second, 0 through 59.
dateGetWeekday(DateTime date) -&gt; int: Sunday=0 through Saturday=6.
dateGetDayOfYear(DateTime date) -&gt; int: Day of year, starting at 1.
dateGetHourOfYear(DateTime date) -&gt; int: Completed hours since January 1 midnight, starting at 0.
dateGetMinuteOfYear(DateTime date) -&gt; int: Completed minutes since January 1 midnight, starting at 0.
dateGetSecondOfYear(DateTime date) -&gt; int: Completed seconds since January 1 midnight, starting at 0.
dateYearSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional year difference. Uses average calendar units, not anniversary counting.
dateMonthSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional month difference. Uses average calendar units, not anniversary counting.
dateWeekSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional week difference.
dateDaySpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional day difference.
dateHourSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional hour difference.
dateMinuteSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional minute difference.
dateSecondSpan(DateTime date1, DateTime date2) -&gt; double: Nonnegative fractional second difference.
dateCompareDatetime(DateTime date1, DateTime date2) -&gt; int: Compare full values: -1, 0 or 1.
dateCompareDate(DateTime date1, DateTime date2) -&gt; int: Compare date parts only: -1, 0 or 1.
dateCompareTime(DateTime date1, DateTime date2) -&gt; int: Compare time parts only: -1, 0 or 1.
dateDateOf(DateTime date) -&gt; DateTime: Remove the time, giving midnight.
dateTimeOf(DateTime date) -&gt; DateTime: Keep time, with date anchored to 0001-01-01.
dateDatetimeString(DateTime date) -&gt; string: Date and time formatted in the system culture.
dateDateString(DateTime date) -&gt; string: Date formatted in the system culture.
dateTimeString(DateTime date) -&gt; string: Time formatted in the system culture.
dateDaysInMonth(DateTime date) -&gt; int: Days in the given month.
dateDaysInYear(DateTime date) -&gt; int: Days in the given year.
dateLeapYear(DateTime date) -&gt; bool: Whether the year is a leap year.
dateIsToday(DateTime date) -&gt; bool: Whether the date is today in the system time zone.
Examples:
var now = this.dateCurrentDatetime();
var birthday = this.dateCreateDate(2030, 5, 12);
var later = this.dateIncDay(birthday, 10);
var difference = this.dateDaySpan(birthday, later); // 10
var label = this.dateDatetimeString(now);
Create commands raise an error for invalid dates/times; validation commands
return false instead. Hours 0..23, minutes/seconds 0..59; no leap seconds. Integer
increments accept negatives; overflow beyond the DateTime range raises an error.
Year/month increments clamp a missing target day to that month&#x27;s last valid day
(e.g. January 31 plus one month). Inputs are never modified.
All spans are absolute, nonnegative, and fractional. A year span is days/365.25;
a month span is days/(365.25/12), not exact calendar anniversaries. Smaller spans
use fixed 7-day weeks, 24-hour days and 60-unit hours/minutes. Year/month values
are approximations even for a complete calendar year/month.
ISO week numbers may belong to the preceding/following ISO week-year;
dateGetYear remains the ordinary calendar year. Weekday is Sunday 0..Saturday 6.
DayOfYear is 1-based; HourOfYear/MinuteOfYear/SecondOfYear count completed units
from January 1 midnight and are 0-based. Compare functions ignore DateTime.Kind;
use consistently interpreted values. DateOf sets time to midnight; TimeOf keeps
all time ticks. System-format strings vary by culture and are for display, not
stable storage. No timer scheduling, waiting or clock modification is performed.</pre>
