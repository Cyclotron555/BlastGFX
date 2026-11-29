namespace BlastGFX;
/// <summary>Shared per-game-process timing supplied by the native preview.</summary>
public static class RuntimeClock
{
    public static string Level { get; private set; }="";
    public static string Background { get; private set; }="";
    public static int Score { get; set; }
    public static int Health { get; set; }=100;
    public static int Lives { get; set; }=3;
    public static bool Ended { get; private set; }
    public static void BeginLevel(string name,string background=""){Level=name;Background=background;Ended=false;rendered=0;}
    public static void UpdateBackground(string name)=>Background=name;
    public static void RequestEnd()=>Ended=true;
    private static int target=60;
    private static double rendered;
    public static int LevelSpeed {get=>target;set {if(value<0||value>1000)throw new ArgumentOutOfRangeException(nameof(value));target=value;}}
    public static double Fps=>rendered;
    public static void UpdateFps(double value){if(!double.IsFinite(value)||value<0)throw new ArgumentOutOfRangeException(nameof(value));rendered=value;}
}
public abstract partial class ValueCommands
{
    public int score {get=>RuntimeClock.Score;set=>RuntimeClock.Score=value;}
    public int health {get=>RuntimeClock.Health;set=>RuntimeClock.Health=value;}
    public int lives {get=>RuntimeClock.Lives;set=>RuntimeClock.Lives=value;}
    public string level=>RuntimeClock.Level;
    public string background=>RuntimeClock.Background;
    public void gameEnd()=>RuntimeClock.RequestEnd();
    public int levelSpeed {get=>RuntimeClock.LevelSpeed;set=>RuntimeClock.LevelSpeed=value;}
    public double fps=>RuntimeClock.Fps;
    public long currentTime=>Environment.TickCount64;
    public int currentYear=>DateTime.Now.Year;
    public int currentMonth=>DateTime.Now.Month;
    public int currentDay=>DateTime.Now.Day;
    public int currentWeekday=>(int)DateTime.Now.DayOfWeek+1;
    public int currentHour=>DateTime.Now.Hour;
    public int currentMinute=>DateTime.Now.Minute;
    public int currentSecond=>DateTime.Now.Second;
}
