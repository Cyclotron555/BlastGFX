using System.Globalization;
namespace BlastGFX;
public abstract partial class ValueCommands
{
    private static bool ValidDate(int year,int month,int day,int hour,int minute,int second) { try { _=new DateTime(year,month,day,hour,minute,second);return true; }catch(ArgumentOutOfRangeException){return false;} }
    /// <summary>Current local date and time.</summary>
    public DateTime dateCurrentDatetime() => DateTime.SpecifyKind(DateTime.Now, DateTimeKind.Unspecified);
    /// <summary>Current local date, at midnight.</summary>
    public DateTime dateCurrentDate() => dateCurrentDatetime().Date;
    /// <summary>Current local time, anchored to 0001-01-01.</summary>
    public DateTime dateCurrentTime() => dateTimeOf(dateCurrentDatetime());
    /// <summary>Create a local wall-clock date and time.</summary>
    public DateTime dateCreateDatetime(int year, int month, int day, int hour, int minute, int second) => new DateTime(year,month,day,hour,minute,second,DateTimeKind.Unspecified);
    /// <summary>Create a date at midnight.</summary>
    public DateTime dateCreateDate(int year, int month, int day) => dateCreateDatetime(year,month,day,0,0,0);
    /// <summary>Create a time anchored to 0001-01-01.</summary>
    public DateTime dateCreateTime(int hour, int minute, int second) => dateCreateDatetime(1,1,1,hour,minute,second);
    /// <summary>Whether all supplied date/time components are valid.</summary>
    public bool dateValidDatetime(int year, int month, int day, int hour, int minute, int second) => ValidDate(year,month,day,hour,minute,second);
    /// <summary>Whether the supplied date is valid.</summary>
    public bool dateValidDate(int year, int month, int day) => ValidDate(year,month,day,0,0,0);
    /// <summary>Whether the supplied time is valid.</summary>
    public bool dateValidTime(int hour, int minute, int second) => ValidDate(1,1,1,hour,minute,second);
    /// <summary>Return a new date shifted by the given integer year count; negative amounts go backward.</summary>
    public DateTime dateIncYear(DateTime date, int amount) => date.AddYears(amount);
    /// <summary>Return a new date shifted by the given integer month count; negative amounts go backward.</summary>
    public DateTime dateIncMonth(DateTime date, int amount) => date.AddMonths(amount);
    /// <summary>Return a new date shifted by the given integer week count; negative amounts go backward.</summary>
    public DateTime dateIncWeek(DateTime date, int amount) => date.AddDays((double)amount*7);
    /// <summary>Return a new date shifted by the given integer day count; negative amounts go backward.</summary>
    public DateTime dateIncDay(DateTime date, int amount) => date.AddDays(amount);
    /// <summary>Return a new date shifted by the given integer hour count; negative amounts go backward.</summary>
    public DateTime dateIncHour(DateTime date, int amount) => date.AddHours(amount);
    /// <summary>Return a new date shifted by the given integer minute count; negative amounts go backward.</summary>
    public DateTime dateIncMinute(DateTime date, int amount) => date.AddMinutes(amount);
    /// <summary>Return a new date shifted by the given integer second count; negative amounts go backward.</summary>
    public DateTime dateIncSecond(DateTime date, int amount) => date.AddSeconds(amount);
    /// <summary>Calendar year.</summary>
    public int dateGetYear(DateTime date) => date.Year;
    /// <summary>Month, 1 through 12.</summary>
    public int dateGetMonth(DateTime date) => date.Month;
    /// <summary>ISO week, 1 through 53; use ISO rules at year boundaries.</summary>
    public int dateGetWeek(DateTime date) => ISOWeek.GetWeekOfYear(date);
    /// <summary>Day of month, starting at 1.</summary>
    public int dateGetDay(DateTime date) => date.Day;
    /// <summary>Hour, 0 through 23.</summary>
    public int dateGetHour(DateTime date) => date.Hour;
    /// <summary>Minute, 0 through 59.</summary>
    public int dateGetMinute(DateTime date) => date.Minute;
    /// <summary>Second, 0 through 59.</summary>
    public int dateGetSecond(DateTime date) => date.Second;
    /// <summary>Sunday=0 through Saturday=6.</summary>
    public int dateGetWeekday(DateTime date) => (int)date.DayOfWeek;
    /// <summary>Day of year, starting at 1.</summary>
    public int dateGetDayOfYear(DateTime date) => date.DayOfYear;
    /// <summary>Completed hours since January 1 midnight, starting at 0.</summary>
    public int dateGetHourOfYear(DateTime date) => (int)(date-new DateTime(date.Year,1,1)).TotalHours;
    /// <summary>Completed minutes since January 1 midnight, starting at 0.</summary>
    public int dateGetMinuteOfYear(DateTime date) => (int)(date-new DateTime(date.Year,1,1)).TotalMinutes;
    /// <summary>Completed seconds since January 1 midnight, starting at 0.</summary>
    public int dateGetSecondOfYear(DateTime date) => (int)(date-new DateTime(date.Year,1,1)).TotalSeconds;
    /// <summary>Nonnegative fractional year difference. Uses average calendar units, not anniversary counting.</summary>
    public double dateYearSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalDays)/365.25;
    /// <summary>Nonnegative fractional month difference. Uses average calendar units, not anniversary counting.</summary>
    public double dateMonthSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalDays)/(365.25/12);
    /// <summary>Nonnegative fractional week difference.</summary>
    public double dateWeekSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalDays)/7;
    /// <summary>Nonnegative fractional day difference.</summary>
    public double dateDaySpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalDays);
    /// <summary>Nonnegative fractional hour difference.</summary>
    public double dateHourSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalHours);
    /// <summary>Nonnegative fractional minute difference.</summary>
    public double dateMinuteSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalMinutes);
    /// <summary>Nonnegative fractional second difference.</summary>
    public double dateSecondSpan(DateTime date1, DateTime date2) => Math.Abs((date2-date1).TotalSeconds);
    /// <summary>Compare full values: -1, 0 or 1.</summary>
    public int dateCompareDatetime(DateTime date1, DateTime date2) => Math.Sign(DateTime.Compare(date1,date2));
    /// <summary>Compare date parts only: -1, 0 or 1.</summary>
    public int dateCompareDate(DateTime date1, DateTime date2) => Math.Sign(DateTime.Compare(date1.Date,date2.Date));
    /// <summary>Compare time parts only: -1, 0 or 1.</summary>
    public int dateCompareTime(DateTime date1, DateTime date2) => Math.Sign(date1.TimeOfDay.CompareTo(date2.TimeOfDay));
    /// <summary>Remove the time, giving midnight.</summary>
    public DateTime dateDateOf(DateTime date) => date.Date;
    /// <summary>Keep time, with date anchored to 0001-01-01.</summary>
    public DateTime dateTimeOf(DateTime date) => new DateTime(1,1,1).AddTicks(date.TimeOfDay.Ticks);
    /// <summary>Date and time formatted in the system culture.</summary>
    public string dateDatetimeString(DateTime date) => date.ToString("G",CultureInfo.CurrentCulture);
    /// <summary>Date formatted in the system culture.</summary>
    public string dateDateString(DateTime date) => date.ToString("d",CultureInfo.CurrentCulture);
    /// <summary>Time formatted in the system culture.</summary>
    public string dateTimeString(DateTime date) => date.ToString("T",CultureInfo.CurrentCulture);
    /// <summary>Days in the given month.</summary>
    public int dateDaysInMonth(DateTime date) => DateTime.DaysInMonth(date.Year,date.Month);
    /// <summary>Days in the given year.</summary>
    public int dateDaysInYear(DateTime date) => DateTime.IsLeapYear(date.Year)?366:365;
    /// <summary>Whether the year is a leap year.</summary>
    public bool dateLeapYear(DateTime date) => DateTime.IsLeapYear(date.Year);
    /// <summary>Whether the date is today in the system time zone.</summary>
    public bool dateIsToday(DateTime date) => date.Date==dateCurrentDate();
}
