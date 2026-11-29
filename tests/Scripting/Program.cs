using BlastGFX;
static class Checks
{
    static int count;
    static void Check(bool ok, string description) { if (!ok) throw new Exception(description); count++; }
    static KeyTransition Down(Key key, double time) => new(key, true, time);
    static KeyTransition Up(Key key, double time) => new(key, false, time);
    public static void Main()
    {
        var scaleProbe = new LifetimeProbe();
        Check(scaleProbe.animationSpeed==1,"animation normal by default");
        scaleProbe.SetVelocity(120,0);scaleProbe.AnimationSpeed(.5);Check(scaleProbe.animationSpeed==.5&&scaleProbe.SpeedX==120,"animation speed independent of movement");
        scaleProbe.AnimationSpeed(0);Check(scaleProbe.animationSpeed==0,"animation pause");scaleProbe.AnimationSpeed(2);Check(scaleProbe.animationSpeed==2,"animation fast playback");
        foreach(var badRate in new[]{-1.0,double.NaN,double.PositiveInfinity,double.MaxValue}){bool invalidRate=false;try{scaleProbe.AnimationSpeed(badRate);}catch(ArgumentOutOfRangeException){invalidRate=true;}Check(invalidRate&&scaleProbe.animationSpeed==2,"invalid animation rate leaves state unchanged");}

        Check(scaleProbe.spriteScale==1 && scaleProbe.physicsScale==1,"default instance scales");
        scaleProbe.spriteSetScale(1.5f); Check(scaleProbe.spriteScale==1.5f && scaleProbe.physicsScale==1.5f,"sprite scale automatically updates physics");
        scaleProbe.physicsScale=.5f; Check(scaleProbe.spriteScale==1.5f && scaleProbe.physicsScale==.5f,"explicit physics override remains available");
        scaleProbe.spriteScale=.75f;Check(scaleProbe.spriteScale==.75f&&scaleProbe.physicsScale==.75f,"sprite assignment resynchronizes physics after override");
        scaleProbe.Scale(0.1);Check(Math.Abs(scaleProbe.spriteScale-0.1f)<.00001f&&scaleProbe.physicsScale==scaleProbe.spriteScale,"simple Scale accepts decimal literals and synchronizes physics");
        bool invalidSimpleScale=false;try{scaleProbe.Scale(double.NaN);}catch(ArgumentOutOfRangeException){invalidSimpleScale=true;}Check(invalidSimpleScale,"Scale rejects invalid sizes");
        scaleProbe.Scale(20);Check(scaleProbe.spriteScale==20&&scaleProbe.physicsScale==20,"growth beyond former cap");
        scaleProbe.Scale(-.2);Check(Math.Abs(scaleProbe.spriteScale-.8f)<.00001f&&scaleProbe.physicsScale==scaleProbe.spriteScale,"negative Scale reduces original size");
        scaleProbe.Scale(-.5);Check(scaleProbe.spriteScale==.5f&&scaleProbe.physicsScale==.5f,"negative half size");
        scaleProbe.Scale(-.95);Check(scaleProbe.spriteScale==.05f,"maximum reduction boundary");
        scaleProbe.Scale(1.2);Check(scaleProbe.spriteScale==1.2f&&scaleProbe.physicsScale==1.2f,"positive Scale enlargement");
        scaleProbe.Scale(-.2);Check(scaleProbe.spriteScale==.8f,"Scale remains absolute rather than cumulative");
        foreach(var invalidSize in new[]{-1.0,-.96,0,double.NegativeInfinity,double.PositiveInfinity,double.MaxValue}){bool scaleRejected=false;try{scaleProbe.Scale(invalidSize);}catch(ArgumentOutOfRangeException){scaleRejected=true;}Check(scaleRejected&&scaleProbe.spriteScale==.8f&&scaleProbe.physicsScale==.8f,"invalid reduction is atomic");}
        scaleProbe.Scale(.75);
        foreach(var bad in new[]{float.NaN,float.PositiveInfinity,0,-1,.01f}) {
            bool visualRejected=false,physicsRejected=false;
            try{scaleProbe.spriteScale=bad;}catch(ArgumentOutOfRangeException){visualRejected=true;}
            try{scaleProbe.physicsScale=bad;}catch(ArgumentOutOfRangeException){physicsRejected=true;}
            Check(visualRejected&&physicsRejected,"invalid scales rejected");
            Check(scaleProbe.spriteScale==.75f&&scaleProbe.physicsScale==.75f,"invalid assignments do not partially update scales");
        }

        RuntimeResources.SpriteExists=name=>name=="s1";var resourceProbe=new Probe();Check(resourceProbe.spriteExists("s1")&&!resourceProbe.spriteExists("missing")&&!resourceProbe.spriteExists("../s1")&&!resourceProbe.spriteExists(""),"sprite resource lookup excludes invalid paths");RuntimeResources.SpriteExists=null;
        RuntimeResources.Exists=(kind,name)=>name=="test";RuntimeResources.Setting=(kind,name,key)=>key=="Font"?"Sans Bold Italic 16":key=="Collision"?"Solid":key=="Sprite"?"s1":"";
        RuntimeResources.BackgroundSize=name=>(320,180);RuntimeResources.PathLookup=name=>new PathDefinition(new[]{new PathPoint(0,0),new PathPoint(3,0),new PathPoint(3,4)});
        Check(resourceProbe.levelExists("test")&&resourceProbe.levelGetName("test")=="test"&&resourceProbe.levelGetName("missing")=="","level resource metadata");
        Check(resourceProbe.soundExists("test")&&!resourceProbe.soundExists("missing")&&resourceProbe.backgroundGetWidth("test")==320&&resourceProbe.backgroundGetHeight("test")==180&&resourceProbe.backgroundGetWidth("missing")==0,"sound existence and background intrinsic dimensions");
        Check(resourceProbe.fontGetBold("test")&&resourceProbe.fontGetItalic("test")&&resourceProbe.fontGetFontName("test")=="Sans Bold Italic 16"&&!resourceProbe.fontGetItalic("missing"),"saved font style metadata");
        Check(resourceProbe.entityGetSolid("test")&&resourceProbe.entityGetSprite("test")=="s1"&&!resourceProbe.entityExists("../test"),"entity default resource metadata");
        Check(resourceProbe.pathGetLength("test")==7&&resourceProbe.pathGetNumber("test")==3&&resourceProbe.pathGetKind("test")==0&&!resourceProbe.pathGetClosed("test"),"path geometry metadata");
        Check(resourceProbe.pathGetX("test",.5)==3&&resourceProbe.pathGetY("test",.5)==.5&&resourceProbe.pathGetPointY("test",2)==4,"path normalized arc-length sampling");
        RuntimePaths.Reset();RuntimeResources.PathLookup=name=>new PathDefinition(new[]{new PathPoint(0,0),new PathPoint(3,0),new PathPoint(3,4)},closed:true);
        Check(resourceProbe.pathGetLength("test")==12&&resourceProbe.pathGetX("test",1)==0&&resourceProbe.pathGetY("test",1)==0,"closed path closing segment");
        bool invalidPath=false;try{resourceProbe.pathGetX("test",1.1);}catch(ArgumentOutOfRangeException){invalidPath=true;}Check(invalidPath,"normalized path position validation");
        var newPath=resourceProbe.pathAdd();Check(resourceProbe.pathExists(newPath)&&resourceProbe.pathGetNumber(newPath)==0,"empty runtime path creation");resourceProbe.pathAddPoint(newPath,10,10,50);resourceProbe.pathAddPoint(newPath,20,10,200);resourceProbe.pathInsertPoint(newPath,1,15,10,100);Check(resourceProbe.pathGetNumber(newPath)==3&&resourceProbe.pathGetPointSpeed(newPath,2)==200,"path add and insert with speed factors");
        resourceProbe.pathSetKind(newPath,1);resourceProbe.pathSetPrecision(newPath,6);Check(resourceProbe.pathGetKind(newPath)==1&&resourceProbe.pathGetPrecision(newPath)==6,"runtime curve settings");
        var duplicatePath=resourceProbe.pathDuplicate(newPath);resourceProbe.pathShift(duplicatePath,10,20);Check(resourceProbe.pathGetPointX(newPath,0)==10&&resourceProbe.pathGetPointX(duplicatePath,0)==20,"duplicate path edits are independent");
        resourceProbe.pathReverse(duplicatePath);Check(resourceProbe.pathGetPointSpeed(duplicatePath,0)==200,"reverse retains point speed");resourceProbe.pathClearPoints(duplicatePath);Check(resourceProbe.pathGetLength(duplicatePath)==0,"empty path length");resourceProbe.pathAssign(duplicatePath,newPath);Check(resourceProbe.pathGetNumber(duplicatePath)==3,"path assign copies");resourceProbe.pathDelete(duplicatePath);Check(!resourceProbe.pathExists(duplicatePath),"runtime path deletion");
        RuntimePaths.Reset();
        RuntimeResources.Exists=null;RuntimeResources.Setting=null;RuntimeResources.BackgroundSize=null;RuntimeResources.PathLookup=null;
        var depthProbe=new Probe();Check(depthProbe.entityDepth==0,"default entity depth");depthProbe.entityDepth=-100;Check(depthProbe.entityDepth==-100,"negative foreground depth");bool invalidDepth=false;try{depthProbe.entityDepth=float.PositiveInfinity;}catch(ArgumentOutOfRangeException){invalidDepth=true;}Check(invalidDepth&&depthProbe.entityDepth==-100,"invalid depth preserves value");
        var appearance=new Probe();Check(appearance.spriteAlpha==1,"sprite opacity defaults opaque");appearance.spriteSetAlpha(.5f);Check(appearance.spriteAlpha==.5f,"fractional sprite opacity");appearance.spriteSetAlpha(0);Check(appearance.spriteAlpha==0,"zero sprite opacity");bool invalidAlpha=false;try{appearance.spriteSetAlpha(float.NaN);}catch(ArgumentOutOfRangeException){invalidAlpha=true;}Check(invalidAlpha&&appearance.spriteAlpha==0,"invalid alpha rejected without changing opacity");
        string displayOperation="";double[] displayArgs=Array.Empty<double>();
        RuntimeDisplay.Query=(op,a,b,c,d)=>{displayOperation=op;displayArgs=new[]{a,b,c,d};return op=="width"?1920:op=="frequency"?59.94:1;};
        var displayProbe=new Probe();Check(displayProbe.displayGetWidth()==1920&&displayProbe.displayGetFrequency()==59.94,"monitor query preserves fractional Hz");
        Check(displayProbe.displaySetSize(1280,720)&&displayOperation=="set"&&displayArgs.SequenceEqual(new double[]{1280,720,-1,-1}),"display size keeps other settings");
        Check(displayProbe.displayTestAll(-1,-1,-1,-1)&&displayOperation=="test","display testing is a distinct native request");
        bool invalidDisplay=false;try{displayProbe.displaySetFrequency(double.NaN);}catch(ArgumentOutOfRangeException){invalidDisplay=true;}Check(invalidDisplay,"display frequency validation");
        RuntimeDisplay.Query=null;
        string windowOperation="",windowArguments="";
        RuntimeWindow.Query=(op,args)=>{windowOperation=op;windowArguments=args;return op=="captionGet"?Convert.ToBase64String(System.Text.Encoding.UTF8.GetBytes("Battle — 2")):op=="mouseX"?"12.5":"1";};
        Check(displayProbe.windowSetCaption("Battle — 2")&&System.Text.Encoding.UTF8.GetString(Convert.FromBase64String(windowArguments))=="Battle — 2","window title wire encoding");
        Check(displayProbe.windowGetCaption()=="Battle — 2"&&displayProbe.windowMouseGetX()==12.5,"window title decoding and fractional client mouse");
        Check(displayProbe.backgroundSetAlpha(.5f)&&windowOperation=="backgroundAlpha"&&windowArguments=="Kg== 0.5","background opacity protocol");
        Check(displayProbe.windowSetRectangle(1,2,1280,720)&&windowOperation=="rectangleSet"&&windowArguments=="1 2 1280 720","window rectangle protocol");
        bool invalidWindow=false;try{displayProbe.windowSetSize(0,720);}catch(ArgumentOutOfRangeException){invalidWindow=true;}Check(invalidWindow,"invalid client size rejected");RuntimeWindow.Query=null;
        var colors=new Probe();
        Check(colors.makeColorRgba(18,52,86,120)==0x12345678u,"RGBA byte ordering");
        Check(colors.colorGetRed(0x12345678u)==18&&colors.colorGetGreen(0x12345678u)==52&&colors.colorGetBlue(0x12345678u)==86&&colors.colorGetAlpha(0x12345678u)==120,"RGBA extraction");
        Check(colors.makeColorHsv(0,255,255)==ValueCommands.colorRed&&colors.makeColorHsv(255,255,255)==ValueCommands.colorRed,"HSV hue wraps red");
        Check(colors.makeColorHsv(85,255,255)==ValueCommands.colorGreen&&colors.makeColorHsv(170,255,255)==ValueCommands.colorBlue,"HSV primaries");
        Check(colors.colorGetHue(ValueCommands.colorGreen)==85&&colors.colorGetSaturation(ValueCommands.colorGray)==0&&colors.colorGetValue(ValueCommands.colorWhite)==255,"HSV extraction");
        Check(colors.mergeColor(ValueCommands.colorTransparent,ValueCommands.colorWhite,.5)==0x80808080u,"RGBA interpolation includes alpha");
        bool badColor=false;try{colors.makeColorRgb(-1,0,0);}catch(ArgumentOutOfRangeException){badColor=true;}Check(badColor,"color channel validation");
        var aliases=new Probe();aliases.direction=450;aliases.speed=120;Check(Math.Abs(aliases.Direction-90)<.001&&Math.Abs(aliases.Speed-120)<.001,"lowercase direction/speed aliases");var aliasRuntime=new ScriptRuntime();aliasRuntime.Add(aliases,0,0);aliasRuntime.Tick(.5f,Array.Empty<KeyTransition>());Check(Math.Abs(aliases.y+60)<.001,"lowercase speed uses pixels per second");aliases.speed=0;Check(aliases.Speed==0&&Math.Abs(aliases.direction-90)<.001,"stopping preserves lowercase direction");
        var coordinates=new Probe();coordinates.x=25;coordinates.y=-40;Check(coordinates.X==25&&coordinates.Y==-40,"lowercase positions alias uppercase coordinates");coordinates.X=60;coordinates.Y=70;Check(coordinates.x==60&&coordinates.y==70,"position aliases remain synchronized");
        var dates=new Probe();var leap=dates.dateCreateDatetime(2024,2,29,13,14,15);var yearStart=dates.dateCreateDate(2024,1,1);
        Check(dates.dateValidDatetime(2024,2,29,23,59,59)&&!dates.dateValidDatetime(2024,2,30,0,0,0),"date/time validation");Check(dates.dateValidDate(2024,2,29)&&!dates.dateValidDate(2023,2,29),"leap date validation");Check(dates.dateValidTime(23,59,59)&&!dates.dateValidTime(24,0,0),"time validation");
        Check(dates.dateGetYear(leap)==2024&&dates.dateGetMonth(leap)==2&&dates.dateGetDay(leap)==29,"date components");Check(dates.dateGetHour(leap)==13&&dates.dateGetMinute(leap)==14&&dates.dateGetSecond(leap)==15,"time components");Check(dates.dateGetWeekday(leap)==4&&dates.dateGetDayOfYear(leap)==60,"weekday and day of year");Check(dates.dateGetWeek(dates.dateCreateDate(2021,1,1))==53,"ISO week boundary");
        Check(dates.dateGetHourOfYear(yearStart)==0&&dates.dateGetMinuteOfYear(yearStart)==0&&dates.dateGetSecondOfYear(yearStart)==0,"year-unit origins");Check(dates.dateGetSecondOfYear(yearStart.AddHours(1))==3600&&dates.dateGetMinuteOfYear(yearStart.AddHours(1))==60&&dates.dateGetHourOfYear(yearStart.AddHours(1))==1,"year-unit increments");
        Check(dates.dateIncYear(leap,1).Day==28&&dates.dateIncMonth(dates.dateCreateDate(2024,1,31),1).Day==29,"calendar increment clamp");Check(dates.dateIncWeek(yearStart,1)==yearStart.AddDays(7)&&dates.dateIncDay(yearStart,-1)==yearStart.AddDays(-1),"week/day increments");Check(dates.dateIncHour(yearStart,1)==yearStart.AddHours(1)&&dates.dateIncMinute(yearStart,1)==yearStart.AddMinutes(1)&&dates.dateIncSecond(yearStart,1)==yearStart.AddSeconds(1),"time increments");
        var spanEnd=yearStart.AddDays(7.5);Check(dates.dateWeekSpan(yearStart,spanEnd)==7.5/7&&dates.dateDaySpan(spanEnd,yearStart)==7.5,"fractional absolute spans");Check(dates.dateHourSpan(yearStart,spanEnd)==180&&dates.dateMinuteSpan(yearStart,spanEnd)==10800&&dates.dateSecondSpan(yearStart,spanEnd)==648000,"time spans");Check(dates.dateYearSpan(yearStart,spanEnd)==7.5/365.25&&dates.dateMonthSpan(yearStart,spanEnd)==7.5/(365.25/12),"average month/year spans");
        Check(dates.dateCompareDatetime(yearStart,leap)==-1&&dates.dateCompareDatetime(leap,yearStart)==1&&dates.dateCompareDatetime(leap,leap)==0,"date compare order");Check(dates.dateCompareDate(leap,leap.AddHours(1))==0&&dates.dateCompareTime(leap,leap.AddDays(1))==0,"date/time-only compare");Check(dates.dateDateOf(leap)==leap.Date&&dates.dateTimeOf(leap)==dates.dateCreateTime(13,14,15),"date/time extraction");
        Check(dates.dateDaysInMonth(leap)==29&&dates.dateDaysInYear(leap)==366&&dates.dateLeapYear(leap),"calendar lengths");Check(dates.dateIsToday(dates.dateCurrentDate()),"today query");Check(dates.dateCurrentTime().Date==DateTime.MinValue.Date&&dates.dateCurrentDatetime().Kind==DateTimeKind.Unspecified,"current values wall clock and time anchor");Check(dates.dateDatetimeString(leap)==leap.ToString("G")&&dates.dateDateString(leap)==leap.ToString("d")&&dates.dateTimeString(leap)==leap.ToString("T"),"culture-formatted date strings");
        var conversion=new Probe();
        Check(conversion.Chr(65)=="A"&&conversion.Chr(0).Length==1&&conversion.Chr(127)[0]==127,"Chr ASCII including control codes");
        Check(conversion.Ord("Apple")==65,"Ord first character");
        Check(conversion.Real(" -1.25e2 ")==-125&&conversion.Real("+.5")==.5,"Real decimal sign and exponent");
        Check(conversion.String(12)=="12"&&conversion.String(12.5)=="12.50"&&conversion.String(-3.125)=="-3.12","String integer fractional and rounding");
        Check(conversion.StringFormat(12.5,8,2)=="   12.50","StringFormat space padding");Check(conversion.StringFormat(-123.5,2,1)=="-123.5","StringFormat never truncates");
        var originalCulture=System.Globalization.CultureInfo.CurrentCulture;try{System.Globalization.CultureInfo.CurrentCulture=new System.Globalization.CultureInfo("fr-FR");Check(conversion.Real("1.5")==1.5&&conversion.String(1.5)=="1.50","conversion ignores system decimal separator");}finally{System.Globalization.CultureInfo.CurrentCulture=originalCulture;}
        void Reject(Action action,string message){bool rejected=false;try{action();}catch(ArgumentException){rejected=true;}catch(FormatException){rejected=true;}Check(rejected,message);}
        Reject(()=>conversion.Chr(128),"Chr rejects out of ASCII");Reject(()=>conversion.Ord(""),"Ord rejects empty");Reject(()=>conversion.Ord("é"),"Ord rejects non-ASCII");Reject(()=>conversion.Real("1,5"),"Real rejects decimal comma");Reject(()=>conversion.Real("NaN"),"Real rejects nonfinite");Reject(()=>conversion.Real("nonsense"),"Real rejects invalid text");Reject(()=>conversion.StringFormat(1,-1,2),"StringFormat rejects negative width");Reject(()=>conversion.StringFormat(1,0,100),"StringFormat rejects unsupported precision");
        Check(conversion.stringPos("cat","a cat")==3&&conversion.stringPos("z","a cat")==0,"stringPos one-based and missing");
        Check(conversion.stringCopy("BlastGFX",6,3)=="GFX"&&conversion.stringCopy("abc",2,99)=="bc","stringCopy ranges");
        Check(conversion.stringCharAt("abc",1)=="a"&&conversion.stringCharAt("abc",4)=="","stringCharAt edge");
        Check(conversion.stringDelete("abcdef",2,3)=="aef"&&conversion.stringDelete("abc",8,2)=="abc","stringDelete");
        Check(conversion.stringInsert("X","abc",2)=="aXbc"&&conversion.stringInsert("X","abc",99)=="abcX","stringInsert");
        Check(conversion.stringReplace("red red","red","blue")=="blue red","stringReplace first only");Check(conversion.stringReplaceAll("red red","red","blue")=="blue blue","stringReplaceAll");
        Check(conversion.stringCount("aa","aaa")==1&&conversion.stringCount("","abc")==0,"stringCount non-overlap and empty search");
        Check(conversion.stringLower("AbC")=="abc"&&conversion.stringUpper("AbC")=="ABC","string case conversion");
        Check(conversion.stringRepeat("ab",3)=="ababab"&&conversion.stringRepeat("x",0)=="","stringRepeat");
        Check(conversion.stringLetters("A1-é!2")=="Aé"&&conversion.stringDigits("a1b2")=="12"&&conversion.stringLettersDigits("a1 !é2")=="a1é2","Unicode-aware letter/digit filters");
        Check(conversion.stringReplaceAll("abc","","X")=="abc"&&conversion.stringPos("","abc")==0,"empty search policy");
        Reject(()=>conversion.stringCopy("abc",0,1),"string index must be positive");Reject(()=>conversion.stringRepeat("a",-1),"negative repeat rejected");Reject(()=>conversion.stringRepeat("aa",int.MaxValue),"repeat output limit");
        Check(new StringLevelProbe().Text=="ABC","string commands available in Level");
        var pointMath=new Probe();Check(pointMath.PointDistance(0,0,3,4)==5,"PointDistance 3-4-5 triangle");Check(pointMath.PointDistance(-8,2,-8,2)==0,"PointDistance identical points");Check(pointMath.PointDistance(-3,-4,0,0)==5,"PointDistance negative coordinates");Check(double.IsFinite(pointMath.PointDistance(0,0,1e200,1e200)),"PointDistance avoids square overflow");
        var arrays=new Probe();var original=new[]{3,1,2,1};Check(arrays.arrayLength(original)==4&&arrays.arrayGet(original,1)==1,"array length and get");arrays.arraySet(original,0,4);Check(original[0]==4,"arraySet mutates one slot");
        Check(arrays.arrayAdd(original,9).SequenceEqual(new[]{4,1,2,1,9})&&original.Length==4,"arrayAdd returns independent resized array");Check(arrays.arrayInsert(original,0,8)[0]==8&&arrays.arrayInsert(original,4,8)[4]==8,"arrayInsert ends");Check(arrays.arrayRemoveAt(original,1).SequenceEqual(new[]{4,2,1}),"arrayRemoveAt");Check(arrays.arrayRemove(original,1).SequenceEqual(new[]{4,2,1}),"arrayRemove first duplicate only");Check(arrays.arrayContains(original,2)&&arrays.arrayIndexOf(original,1)==1&&arrays.arrayIndexOf(original,9)==-1,"array search");
        var copied=arrays.arrayCopy(original);copied[0]=99;Check(original[0]==4,"arrayCopy slot isolation");Check(arrays.arrayReverse(original).SequenceEqual(new[]{1,2,1,4}),"arrayReverse");Check(arrays.arraySort(original).SequenceEqual(new[]{1,1,2,4})&&original[0]==4,"arraySort preserves original");Check(arrays.arraySort(new[]{"b","A","a"}).SequenceEqual(new[]{"A","a","b"}),"arraySort ordinal strings");Check(arrays.arrayShuffle(original).Order().SequenceEqual(original.Order()),"arrayShuffle preserves multiset");Check(arrays.arrayClear(original).Length==0&&original.Length==4,"arrayClear returns empty");Check(arrays.arrayResize(original,6).SequenceEqual(new[]{4,1,2,1,0,0})&&arrays.arrayResize(original,2).SequenceEqual(new[]{4,1}),"arrayResize defaults and truncation");
        Check(original.count==4&&original.total==8&&original.first==4&&original.last==1,"array count/total/first/last properties");var emptyArray=Array.Empty<int>();Check(emptyArray.count==0&&emptyArray.total==0,"empty array count properties");bool emptyFirst=false;try{_=emptyArray.first;}catch(InvalidOperationException){emptyFirst=true;}Check(emptyFirst,"empty first raises clear error");
        Check(original.high==4&&original.low==1,"numeric array high/low");Check(new[]{-9,-2,-5}.high==-2&&new[]{-9,-2,-5}.low==-9,"negative array extremes");Check(new[]{1.25,9.5}.high==9.5&&new[]{1m,2m}.low==1m,"extremes preserve numeric type");bool emptyHigh=false;try{_=emptyArray.high;}catch(InvalidOperationException){emptyHigh=true;}Check(emptyHigh,"empty numeric extremes raise clear error");
        Check(new[]{5,12,-3}.total==14&&new[]{1.25,2.5}.total==3.75,"numeric total sums values");bool sumOverflow=false;try{_=new[]{int.MaxValue,1}.total;}catch(OverflowException){sumOverflow=true;}Check(sumOverflow,"integer total overflow is checked");
        Check(arrays.arrayOrderAscending(original).SequenceEqual(new[]{1,1,2,4})&&arrays.arrayOrderDescending(original).SequenceEqual(new[]{4,2,1,1})&&original[0]==4,"ascending/descending copies preserve original and duplicates");Check(arrays.arrayOrderDescending(new[]{"A","b","a"}).SequenceEqual(new[]{"b","a","A"}),"descending ordinal string ordering");
        Check(Math.Abs(new[]{5,12,-3}.average-14d/3)<1e-12&&new[]{1m,2m}.average==1.5,"numeric array average fractional result");Check(double.IsFinite(new[]{double.MaxValue,double.MaxValue}.average),"average avoids intermediate summation overflow");bool emptyAverage=false;try{_=Array.Empty<int>().average;}catch(InvalidOperationException){emptyAverage=true;}Check(emptyAverage,"empty average throws");
        Check(arrays.arrayMinIndex(new[]{8,-2,-2,9})==1&&arrays.arrayMaxIndex(new[]{9,9,1})==0&&arrays.arrayMinIndex(Array.Empty<int>())==-1,"extreme indices first ties and empty");
        Check(arrays.arrayUnique(new[]{3,1,3,2,1}).SequenceEqual(new[]{3,1,2}),"arrayUnique stable first occurrence");
        Check(arrays.arraySlice(new[]{1,2,3},1,9).SequenceEqual(new[]{2,3})&&arrays.arraySlice(new[]{1,2},2,1).Length==0,"arraySlice clamps length and permits end");
        Check(arrays.arrayJoin(new[]{1,2},new[]{3,4}).SequenceEqual(new[]{1,2,3,4}),"arrayJoin keeps both orders");
        Check(arrays.arrayFind(new[]{1,2,3},value=>value>1)==2&&arrays.arrayFind(new[]{1,2},value=>value>9)==0,"arrayFind first match and missing value default");
        Check(arrays.arrayFilter(new[]{1,2,3,4},value=>value%2==0).SequenceEqual(new[]{2,4}),"arrayFilter preserves matching order");
        int predicates=0;Check(arrays.arrayAny(new[]{1,2,3},value=>{predicates++;return value==2;})&&predicates==2,"arrayAny short circuits");predicates=0;Check(!arrays.arrayAll(new[]{1,2,3},value=>{predicates++;return value<2;})&&predicates==2,"arrayAll short circuits");Check(!arrays.arrayAny(Array.Empty<int>(),value=>true)&&arrays.arrayAll(Array.Empty<int>(),value=>false),"empty Any/All semantics");
        var qa=new ArrayQueryProbe{hitPoints=2,x=30};var qb=new ArrayQueryProbe{hitPoints=1,x=20};var qc=new ArrayQueryProbe{hitPoints=2,x=10};var actors=new[]{qa,qb,qc};
        var healthOrder=arrays.arrayOrderBy(actors,"hitPoints");Check(ReferenceEquals(healthOrder[0],qb)&&ReferenceEquals(healthOrder[1],qa)&&ReferenceEquals(healthOrder[2],qc),"named field ordering is stable");var reverseHealth=arrays.arrayOrderBy(actors,"hitPoints",false);Check(ReferenceEquals(reverseHealth[0],qa)&&ReferenceEquals(reverseHealth[1],qc),"descending key ordering retains ties");
        int keyCalls=0;var selectedOrder=arrays.arrayOrderBy(actors,item=>{keyCalls++;return item.x;});Check(ReferenceEquals(selectedOrder[0],qc)&&keyCalls==3&&ReferenceEquals(actors[0],qa),"selector ordering reads once and preserves input");
        Check(arrays.arrayOrderBy(new[]{"b","A","a"},value=>value).SequenceEqual(new[]{"A","a","b"}),"selector ordinal string keys");Check(arrays.arrayFind(actors,item=>item.hitPoints>9)==null,"missing entity Find returns null");Check(arrays.arrayUnique(new[]{qa,qb,qa}).Length==2,"Unique compares entities by identity");
        bool invalidSlice=false;try{arrays.arraySlice(new[]{1},2,0);}catch(ArgumentOutOfRangeException){invalidSlice=true;}Check(invalidSlice,"slice rejects invalid start");bool missingProperty=false;try{arrays.arrayOrderBy(actors,"absent");}catch(ArgumentException){missingProperty=true;}catch(InvalidOperationException){missingProperty=true;}Check(missingProperty,"named ordering rejects absent property");
        RuntimeClock.BeginLevel("runtimeTest","b1");var environment=new Probe();Check(environment.level=="runtimeTest"&&environment.background=="b1","current level/background conditions");RuntimeClock.UpdateBackground("b2");Check(environment.background=="b2","background telemetry updates");environment.levelSpeed=75;Check(new Probe().levelSpeed==75,"level speed shared across scripts");RuntimeClock.UpdateFps(48.5);Check(environment.fps==48.5,"fps uses host telemetry");long uptime=Environment.TickCount64;Check(environment.currentTime>=uptime&&environment.currentTime<=Environment.TickCount64,"uptime milliseconds");Check(environment.currentYear==DateTime.Now.Year&&environment.currentMonth==DateTime.Now.Month&&environment.currentDay==DateTime.Now.Day&&environment.currentWeekday==(int)DateTime.Now.DayOfWeek+1,"current calendar properties and weekday convention");Check(environment.currentHour>=0&&environment.currentHour<24&&environment.currentMinute>=0&&environment.currentMinute<60&&environment.currentSecond>=0&&environment.currentSecond<60,"current clock ranges");
        var endRuntime=new ScriptRuntime();var ending=new GameEndProbe();var afterEnd=new LifetimeProbe();endRuntime.Add(ending,0,0);endRuntime.Add(afterEnd,0,0);endRuntime.Tick(.1f,Array.Empty<KeyTransition>());Check(RuntimeClock.Ended&&afterEnd.Steps==0&&ending.x==0,"gameEnd stops subsequent callbacks and movement");environment.gameEnd();RuntimeClock.BeginLevel("","");RuntimeClock.LevelSpeed=60;
        var lifeA=new Probe();var lifeB=new Probe();lifeA.lives=3;lifeA.lives--;Check(lifeB.lives==2,"lives shared across entities");lifeB.lives=0;Check(lifeA.lives==0&&!RuntimeClock.Ended,"zero lives does not automatically end game");lifeA.lives=-1;Check(lifeB.lives==-1,"lives permits explicit game rules below zero");lifeA.lives=3;
        lifeA.score=0;lifeA.health=100;lifeB.score+=50;lifeB.health-=25;Check(lifeA.score==50&&lifeA.health==75,"score and health shared globally");lifeA.health=0;Check(!RuntimeClock.Ended,"zero health does not implicitly end game");lifeA.health=100;lifeA.score=0;
        var math=new Probe();bool Near(double a,double b)=>Math.Abs(a-b)<1e-10;
        Check(math.Abs(-4)==4,"Abs");Check(math.Sign(-10)==-1&&math.Sign(0)==0&&math.Sign(8)==1,"Sign");
        Check(math.Round(2.5)==2&&math.Round(3.5)==4&&math.Round(-2.5)==-2,"Round midpoint-even");
        Check(math.Floor(-2.1)==-3,"Floor negative");Check(math.Ceil(-2.1)==-2,"Ceil negative");Check(math.Frac(-2.75)==-.75,"Frac signed");
        Check(math.Sqrt(81)==9&&double.IsNaN(math.Sqrt(-1)),"Sqrt domain");Check(math.Sqr(-5)==25,"Sqr");Check(math.Power(2,3)==8,"Power");
        Check(Near(math.Exp(1),Math.E),"Exp");Check(Near(math.Ln(Math.E),1)&&double.IsNegativeInfinity(math.Ln(0)),"Ln domain");
        Check(math.Log2(8)==3,"Log2");Check(math.Log10(100)==2,"Log10");Check(Near(math.LogN(2,8),3)&&double.IsNaN(math.LogN(1,8)),"LogN base-first");
        Check(Near(math.Sin(math.DegToRad(90)),1),"Sin radians");Check(Near(math.Cos(0),1),"Cos");Check(Near(math.Tan(Math.PI/4),1),"Tan");
        Check(Near(math.ArcSin(1),Math.PI/2)&&double.IsNaN(math.ArcSin(2)),"ArcSin domain");Check(Near(math.ArcCos(-1),Math.PI),"ArcCos");
        Check(Near(math.ArcTan(1),Math.PI/4),"ArcTan");Check(Near(math.ArcTan2(1,-1),3*Math.PI/4),"ArcTan2 quadrant and argument order");
        Check(Near(math.DegToRad(180),Math.PI),"DegToRad");Check(Near(math.RadToDeg(Math.PI),180),"RadToDeg");
        Check(new MathLevelProbe().Result==5,"math commands inherited by Level code");
        var lifetime=new ScriptRuntime();var doomed=new LifetimeProbe();var lifetimeObserver=new Probe();lifetime.Add(doomed,0,0,"enemy");lifetime.Add(lifetimeObserver,0,0,"observer");doomed.speed=50;doomed.entityDestroy();doomed.entityDestroy();lifetime.Tick(.1f,Array.Empty<KeyTransition>());Check(doomed.isDestroyed&&doomed.Steps==0&&doomed.speed==0,"destroy is idempotent and stops callbacks/movement");Check(lifetimeObserver.FindEntity("enemy")==null&&lifetimeObserver.InstanceTotal("enemy")==0,"destroy removes lookups and counts");
        var references=new ScriptRuntime();var owner=new ReferenceProbe();var target=new Probe();var secondTarget=new Probe();
        references.Add(owner,10,20,"player",false);references.Add(target,30,40,"enemy",false);references.Add(secondTarget,50,60,"enemy",false);references.InitializeAll();references.InitializeAll();
        Check(owner.Created==1&&ReferenceEquals(owner.Target,target),"On Spawn resolves later registered entity exactly once");
        Check(owner.FindEntity("missing")==null&&owner.FindEntity("Enemy")==null,"entity lookup is level scoped and case sensitive");
        var enemies=owner.FindEntities("enemy");Check(enemies.Length==2&&ReferenceEquals(enemies[1],secondTarget),"all references preserve creation order");
        enemies[0]=owner;Check(ReferenceEquals(owner.FindEntity("enemy"),target),"reference arrays are isolated snapshots");
        target.Sprite("enemySheet",2,1,6);Check(target.CurrentSprite=="enemySheet"&&owner.CurrentSprite==null,"sprite assignment affects target only");
        owner.Target!.SetPosition(90,100);Check(target.X==90&&target.Y==100&&owner.X==10,"target position assignment preserves owner");
        Check(owner.EntityName=="player"&&target.EntityName=="enemy","references expose resource names");
        var otherLevel=new ScriptRuntime();var isolated=new Probe();otherLevel.Add(isolated,0,0,"isolated");Check(isolated.FindEntity("enemy")==null,"references do not cross runtimes");
        for(int i=0;i<128;i++){var chosen=owner.RandomEntity(target,secondTarget);Check(ReferenceEquals(chosen,target)||ReferenceEquals(chosen,secondTarget),"RandomEntity returns an existing entity reference");}
        var selectedEntity=owner.RandomEntity(target);selectedEntity.Sprite("chosen",1,1);Check(target.CurrentSprite=="chosen"&&owner.CurrentSprite==null,"RandomEntity result changes selected entity");
        bool emptyEntities=false;try{owner.RandomEntity();}catch(ArgumentException){emptyEntities=true;}Check(emptyEntities,"RandomEntity rejects no choices");
        bool nullEntities=false;try{owner.RandomEntity(target,null!);}catch(ArgumentException){nullEntities=true;}Check(nullEntities,"RandomEntity rejects missing entity reference");
        var fromArray=owner.RandomEntity(owner.FindEntities("enemy"));Check(ReferenceEquals(fromArray,target)||ReferenceEquals(fromArray,secondTarget),"RandomEntity accepts array from FindEntities");
        Check(owner.entityCount("enemy")==2&&owner.entityCount(target)==2&&owner.entityCount("missing")==0&&owner.entityCount(owner.all)==3,"entityCount name/reference and missing type");
        var returned=owner.entityReturnArray("enemy");Check(returned.Length==2&&ReferenceEquals(returned[0],target),"entityReturnArray name returns references in order");Check(owner.entityReturnArray(target).Length==2&&owner.entityReturnArray(owner.all).Length==3&&owner.entityReturnArray("missing").Length==0,"entityReturnArray reference/all/missing");
        var entityArray=owner.entityReturnArray("enemy");entityArray[0].speed=75;Check(Math.Abs(target.speed-75)<.001,"entity array element retains actual instance reference");
        var numbers=new[]{10,20,30};numbers[1]=25;int arraySum=0;for(var i=0;i<numbers.Length;i++)arraySum+=numbers[i];Check(arraySum==65,"array declaration indexing assignment and for loop");int foreachSum=0;foreach(var number in numbers)foreachSum+=number;Check(foreachSum==65,"foreach over array");
        var frameProbe=new Probe();frameProbe.Sprite("s1",3,1,6);
        Check(frameProbe.CurrentSprite=="s1"&&frameProbe.SpriteRow==3&&frameProbe.SpriteFirstColumn==1&&frameProbe.SpriteLastColumn==6,"Sprite assigns sheet and inclusive frame range");
        frameProbe.Sprite("s1",2,4);Check(frameProbe.SpriteLastColumn==4,"Sprite single exact frame");
        bool badFrames=false;try{frameProbe.Sprite("s1",0,1);}catch(ArgumentOutOfRangeException){badFrames=true;}Check(badFrames,"Sprite rejects nonpositive row");
        frameProbe.Sprite("s1");Check(frameProbe.SpriteRow==0&&frameProbe.SpriteFirstColumn==0,"Sprite one argument restores saved sheet selection");
        var choices=new Probe();
        Check(choices.randomChoiceInt(7)==7,"randomChoiceInt single value");
        for(int i=0;i<128;i++){var picked=choices.randomChoiceInt(-4,10,80,1000);Check(picked is -4 or 10 or 80 or 1000,"randomChoiceInt returns a supplied number only");}
        bool emptyChoice=false;try{choices.randomChoiceInt(Array.Empty<int>());}catch(ArgumentException){emptyChoice=true;}Check(emptyChoice,"randomChoiceInt rejects empty array");
        bool nullChoice=false;try{choices.randomChoiceInt(null!);}catch(ArgumentNullException){nullChoice=true;}Check(nullChoice,"randomChoiceInt rejects null array");
        var randomProbe=new Probe();
        int integerRandom=randomProbe.IRandomRange(1,10);Check(integerRandom>=1&&integerRandom<=10,"IRandomRange integer assignment");
        var decimalFromIntegers=randomProbe.RandomRange(1,10);Check(decimalFromIntegers is float,"RandomRange with integer arguments still returns floating point");
        float decimalRandom = randomProbe.RandomRange(.1, 1.0);
        float floatRandom = randomProbe.RandomRange(.1f, 1f);
        Check(decimalRandom>=.1f&&decimalRandom<1&&floatRandom>=.1f&&floatRandom<1,"decimal random overloads");
        Check(randomProbe.RandomRange(.25,.25)==.25&&randomProbe.RandomRange(.25f,.25f)==.25f,"equal decimal limits");
        for(int i=0;i<512;i++){double v=randomProbe.RandomRange(-float.MaxValue,float.MaxValue);Check(double.IsFinite(v),"wide random range stays finite");v=randomProbe.RandomRange(-.1,1.0);Check(v>=-.1f&&v<1,"signed decimal range");}
        Check(randomProbe.RandomRange(1.0,Math.BitIncrement(1.0))==1.0,"adjacent double bounds");
        foreach(var limits in new[]{(double.NaN,1.0),(0.0,double.PositiveInfinity),(2.0,1.0)}){bool badRandom=false;try{randomProbe.RandomRange(limits.Item1,limits.Item2);}catch(ArgumentOutOfRangeException){badRandom=true;}Check(badRandom,"invalid decimal random bounds");}
        double levelRandom=new MathLevelProbe().RandomRange(.1,1.0);Check(levelRandom>=.1&&levelRandom<1,"Level decimal random");
        var fixedValue=randomProbe.IRandomRange(7,7);Check(fixedValue==7,"Random result assigned with var and equal limits");
        bool sawZero=false,sawOne=false;
        for(int i=0;i<512;i++){var value=randomProbe.IRandomRange(0,1);Check(value>=0&&value<=1,"Random inclusive range");sawZero|=value==0;sawOne|=value==1;}
        Check(sawZero&&sawOne,"Random includes both endpoints");
        for(int i=0;i<128;i++){var value=randomProbe.IRandomRange(-10,10);Check(value>=-10&&value<=10,"Random signed range");randomProbe.IRandomRange(int.MinValue,int.MaxValue);}
        bool invalidRandom=false;try{randomProbe.IRandomRange(5,2);}catch(ArgumentOutOfRangeException){invalidRandom=true;}Check(invalidRandom,"Random rejects reversed limits");
        var physicsRuntime=new ScriptRuntime();var physicsProbe=new Probe();physicsRuntime.Add(physicsProbe,0,0);
        physicsRuntime.SynchronizePhysics(physicsProbe,30,140,true);physicsProbe.SpeedX=240;
        Check(physicsProbe.Grounded&&physicsProbe.SpeedY==140,"horizontal control preserves physics fall velocity");
        physicsProbe.SpeedY=-480;physicsRuntime.Tick(.01f,Array.Empty<KeyTransition>());
        Check(physicsProbe.Y<0&&physicsProbe.SpeedX==240,"jump changes vertical speed while retaining horizontal movement");
        physicsRuntime.SynchronizePhysics(physicsProbe,240,-470,false);
        Check(!physicsProbe.Grounded,"airborne contact state clears grounded");
        var mouseRuntime=new ScriptRuntime();var mouseProbe=new Probe();mouseRuntime.Add(mouseProbe,0,0);
        mouseRuntime.Tick(.016f,Array.Empty<KeyTransition>(),false,new MouseFrame(120,230,new[]{new MouseTransition(MouseButton.Left,true,1)}));
        Check(mouseProbe.MousePressed(MouseButton.Left)&&mouseProbe.MouseDown(MouseButton.Left)&&mouseProbe.MouseX==120&&mouseProbe.MouseY==230&&mouseProbe.mouseX==120&&mouseProbe.mouseY==230&&mouseProbe.mouseButton==MouseButton.Left,"mouse press and Level coordinates");
        mouseRuntime.Tick(.016f,Array.Empty<KeyTransition>(),false,new MouseFrame(150,250,Array.Empty<MouseTransition>()));
        Check(!mouseProbe.MousePressed(MouseButton.Left)&&mouseProbe.MouseDown(MouseButton.Left),"mouse held across frames");
        mouseRuntime.Tick(.016f,Array.Empty<KeyTransition>(),false,new MouseFrame(150,250,new[]{new MouseTransition(MouseButton.Left,false,1.1)}));
        Check(mouseProbe.MouseReleased(MouseButton.Left)&&mouseProbe.MouseTapped(MouseButton.Left)&&!mouseProbe.MouseDown(MouseButton.Left)&&mouseProbe.mouseButton==MouseButton.None,"mouse release and tap");
        mouseRuntime.Tick(.016f,Array.Empty<KeyTransition>(),false,new MouseFrame(150,250,new[]{new MouseTransition(MouseButton.Right,true,2)}));
        mouseRuntime.Tick(.016f,Array.Empty<KeyTransition>(),true);
        Check(!mouseProbe.MouseDown(MouseButton.Right)&&!mouseProbe.MouseTapped(MouseButton.Right)&&mouseProbe.mouseButton==MouseButton.None,"focus reset cancels mouse without tap");
        var runtime = new ScriptRuntime(); var a = new Probe(); var b = new Probe();
        runtime.Add(a, 10, 20); runtime.Add(b, 30, 40);
        Check(a.Creates == 1 && a.CreatedX == 10, "Create once with starting coordinates");
        runtime.Tick(.02f, new[] { Down(Key.Q, 1), Down(Key.Q, 1.01) });
        Check(a.Events.SequenceEqual(new[] { "press:Q", "hold:Q", "step" }), "repeat suppressed; press, hold, Step ordering");
        Check(b.Events.SequenceEqual(a.Events), "all instances receive keyboard input");
        Check(a.KeyPressed(Key.Q) && a.KeyDown(Key.Q), "polling visible for the entire frame");
        a.Events.Clear(); runtime.Tick(.02f, Array.Empty<KeyTransition>());
        Check(a.Events.SequenceEqual(new[] { "hold:Q", "step" }) && !a.KeyPressed(Key.Q), "held fires each Step without repeated press");
        a.Events.Clear(); runtime.Tick(.02f, new[] { Up(Key.Q, 1.2) });
        Check(a.Events.SequenceEqual(new[] { "release:Q", "tap:Q", "step" }) && !a.KeyDown(Key.Q), "short press taps on release");
        a.Events.Clear(); runtime.Tick(.01f, new[] { Down(Key.F24, 2), Up(Key.F24, 2.1) });
        Check(a.Events.SequenceEqual(new[] { "press:F24", "release:F24", "tap:F24", "step" }), "quick press/release between Steps is preserved");
        runtime.Tick(.01f, new[] { Down(Key.LeftShift, 3), Down(Key.Keypad1, 3) });
        Check(a.KeyDown(Key.LeftShift) && a.KeyDown(Key.Keypad1), "simultaneous modifiers and keypad");
        runtime.Tick(.01f, new[] { Up(Key.LeftShift, 4), Up(Key.Keypad1, 4) });
        Check(!a.KeyTapped(Key.LeftShift) && !a.KeyTapped(Key.Keypad1), "long hold is not a tap");
        runtime.Tick(.01f, new[] { Down(Key.Q, 5) }); a.Events.Clear();
        runtime.Tick(.01f, Array.Empty<KeyTransition>(), true);
        Check(!a.KeyDown(Key.Q) && a.Events.SequenceEqual(new[] { "step" }), "focus reset clears held keys without false taps/releases");
        foreach (var key in Enum.GetValues<Key>().Where(k => k != Key.Unknown))
        {
            runtime.Tick(.01f, new[] { Down(key, 6), Up(key, 6.05) });
            Check(a.KeyPressed(key) && a.KeyReleased(key) && a.KeyTapped(key), "key coverage: " + key);
        }
        a.SetPosition(0, 0); a.SetVelocity(100, -50);
        runtime.Tick(.1f, Array.Empty<KeyTransition>());
        Check(Math.Abs(a.X-10)<.001 && Math.Abs(a.Y+5)<.001, "velocity uses seconds");
        a.Stop(); a.Move(3,4); Check(Math.Abs(a.DistanceTo(13,-1))<.001, "relative movement and distance");
        a.SetPosition(0,0); a.MoveTowardsPoint(1,0,100); runtime.Tick(.1f, Array.Empty<KeyTransition>()); Check(a.X==1 && a.SpeedX==0, "MoveTowardsPoint clamps at target and stops velocity");
        a.SetPosition(0,0); a.MoveTowardsPoint(100,0,10); runtime.Tick(.1f, Array.Empty<KeyTransition>()); Check(Math.Abs(a.X-1)<.001, "MoveTowardsPoint uses DeltaTime");
        var targetRuntime=new ScriptRuntime(); var targetProbe=new Probe(); targetRuntime.Add(targetProbe,0,0);
        targetProbe.MoveTowardsPoint(100,0,200); targetProbe.Speed=12;
        targetRuntime.Tick(.5f,Array.Empty<KeyTransition>());
        Check(Math.Abs(targetProbe.X-6)<.001 && Math.Abs(targetProbe.Speed-12)<.001,"Speed overrides point movement speed");
        targetProbe.Speed=0; targetRuntime.Tick(.5f,Array.Empty<KeyTransition>());
        Check(Math.Abs(targetProbe.X-6)<.001,"zero Speed pauses point movement");
        targetProbe.Speed=1000; targetRuntime.Tick(.5f,Array.Empty<KeyTransition>());
        Check(targetProbe.X==100 && targetProbe.Speed==0,"point movement persists and clamps after override");
        bool rejected=false; try { a.SetPosition(4,float.NaN); } catch(ArgumentOutOfRangeException) { rejected=true; }
        Check(rejected && Math.Abs(a.X-1)<.001, "invalid movement is rejected atomically");
        var r1=new ScriptRuntime(); var p1=new Probe(); r1.Add(p1,0,0); p1.SetVelocity(200,0);
        var r2=new ScriptRuntime(); var p2=new Probe(); r2.Add(p2,0,0); p2.SetVelocity(200,0);
        for(int i=0;i<30;i++) r1.Tick(1f/30,Array.Empty<KeyTransition>());
        for(int i=0;i<120;i++) r2.Tick(1f/120,Array.Empty<KeyTransition>());
        Check(Math.Abs(p1.X-p2.X)<.001, "speed is independent of update frequency");
        a.SetMotion(90,100);
        Check(Math.Abs(a.SpeedX)<.001 && Math.Abs(a.SpeedY+100)<.001, "90 degrees points up");
        a.Stop(); a.Speed=50;
        Check(Math.Abs(a.Direction-90)<.001 && Math.Abs(a.SpeedY+50)<.001, "stop retains direction for restart");
        a.Direction=450;
        Check(Math.Abs(a.Direction-90)<.001 && Math.Abs(a.Speed-50)<.001, "direction normalizes and preserves speed");
        a.SetMotion(0,100); a.AddMotion(90,100);
        Check(Math.Abs(a.SpeedX-100)<.001 && Math.Abs(a.SpeedY+100)<.001 && Math.Abs(a.Direction-45)<.001, "AddMotion combines vectors");
        a.SetPosition(0,0); a.MoveTowardsDirection(270,20);
        Check(Math.Abs(a.Y-20)<.001 && Math.Abs(a.SpeedX-100)<.001, "directional displacement preserves velocity");
        Check(Math.Abs(a.DirectionTo(0,0)-90)<.001, "DirectionTo uses screen coordinates");
        a.SetPosition(-16,48); a.SnapToGrid(32,32);
        Check(a.X==-32 && a.Y==64, "grid snaps negative positions and half values predictably");
        a.SetPosition(-210,330); a.WrapPosition(0,0,100,100);
        Check(a.X==90 && a.Y==30, "wrapping preserves multi-width overshoot");
        a.SetPosition(100,100); a.WrapPosition(0,0,100,100);
        Check(a.X==0 && a.Y==0, "wrapping upper boundary returns to lower boundary");
        rejected=false; try { a.SnapToGrid(0,32); } catch(ArgumentOutOfRangeException) { rejected=true; }
        Check(rejected && a.X==0 && a.Y==0, "invalid grid leaves position unchanged");
        rejected=false; var oldSpeed=a.Speed; try { a.SetMotion(0,-1); } catch(ArgumentOutOfRangeException) { rejected=true; }
        Check(rejected && a.Speed==oldSpeed, "negative speed leaves motion unchanged");
        var timersRuntime=new ScriptRuntime(); var timer=new TimerProbe(); var otherTimer=new TimerProbe();
        timersRuntime.Add(timer,0,0); timersRuntime.Add(otherTimer,0,0);
        timer.SetTimer("reload",.5);
        timersRuntime.Tick(.25f,Array.Empty<KeyTransition>());
        Check(timer.Fired.Count==0 && Math.Abs(timer.GetTimerRemaining("reload")-.25)<1e-6, "timer counts down in seconds");
        timersRuntime.Tick(.25f,Array.Empty<KeyTransition>());
        Check(timer.Fired.SequenceEqual(new[]{"reload"}) && !timer.IsTimerActive("reload"), "timer fires once and becomes inactive");
        Check(otherTimer.Fired.Count==0, "timers belong to each instance");
        timer.SetTimer("cancel",.1); Check(timer.CancelTimer("cancel") && !timer.CancelTimer("cancel"), "cancel reports whether an timer existed");
        timer.SetTimer("reset",.1); timer.SetTimer("reset",1);
        timersRuntime.Tick(.25f,Array.Empty<KeyTransition>());
        Check(!timer.Fired.Contains("reset") && timer.IsTimerActive("reset"), "setting same timer replaces countdown");
        timer.CancelTimer("reset"); timer.Repeat=true; timer.SetTimer("repeat",.1);
        timersRuntime.Tick(.5f,Array.Empty<KeyTransition>());
        Check(timer.Fired.Count(n=>n=="repeat")==1 && timer.IsTimerActive("repeat"), "rearmed timer cannot loop within same update");
        timersRuntime.Tick(.125f,Array.Empty<KeyTransition>());
        Check(timer.Fired.Count(n=>n=="repeat")==2, "rearmed timer fires in later update");
        timer.CancelTimer("repeat"); timer.SetTimer("a",.1); timer.SetTimer("b",.1);
        timersRuntime.Tick(.125f,Array.Empty<KeyTransition>());
        Check(timer.Fired.Contains("a") && !timer.Fired.Contains("b"), "callback can cancel another due timer");
        timer.SetFromStep=true; timersRuntime.Tick(.5f,Array.Empty<KeyTransition>());
        Check(!timer.Fired.Contains("fromStep") && Math.Abs(timer.GetTimerRemaining("fromStep")-.125)<1e-6, "new Step timer does not consume elapsed time retroactively");
        timersRuntime.Tick(.125f,Array.Empty<KeyTransition>());
        Check(timer.Fired.Contains("fromStep"), "Step scheduled timer fires in next update");
        rejected=false; try { timer.SetTimer("bad",0); } catch(ArgumentOutOfRangeException) { rejected=true; }
        Check(rejected && !timer.IsTimerActive("bad") && timer.GetTimerRemaining("missing")==0, "invalid delays rejected and missing countdown is zero");
        var cr=new ScriptRuntime(); var c1=new CountdownProbe(); var c2=new CountdownProbe(); cr.Add(c1,0,0); cr.Add(c2,0,0);
        cr.Tick(.25f,Array.Empty<KeyTransition>());
        Check(Math.Abs(c1.t.Remaining-.75)<.0001,"countdown subtracts DeltaTime");
        c1.Count=false; cr.Tick(.25f,Array.Empty<KeyTransition>());
        Check(c1.t.Remaining==.75 && c2.t.Remaining==.5,"countdowns pause without decrement and are per instance");
        c1.Count=true; cr.Tick(1,Array.Empty<KeyTransition>());
        Check(c1.t==0 && c1.t.JustFinished,"countdown clamps exactly to zero and signals expiry");
        cr.Tick(.1f,Array.Empty<KeyTransition>());
        Check(c1.t==0 && !c1.t.JustFinished,"expired countdown does not signal twice");
        c1.t=2; cr.Tick(.5f,Array.Empty<KeyTransition>());
        Check(c1.t.Remaining==1.5,"numeric assignment resets countdown");
        var counts=new ScriptRuntime();var first=new Probe();var second=new Probe();var third=new Probe();
        counts.Add(first,0,0,"enemy");counts.Add(second,0,0,"enemy");counts.Add(third,0,0,"player");
        Check(first.InstanceTotal("enemy")==2 && third.InstanceTotal("player")==1,"InstanceTotal counts resource names across instances");
        Check(first.InstanceTotal("missing")==0 && first.InstanceTotal("Enemy")==0,"InstanceTotal zero and exact case matching");
        var withUnscripted=new ScriptRuntime(name=>name=="berry"?3:0);var observer=new Probe();withUnscripted.Add(observer,0,0,"player");
        Check(observer.InstanceTotal("berry")==3,"host count includes unscripted entities");
        int liveCount=2;var liveRuntime=new ScriptRuntime(name=>name=="item"?liveCount:0);var counter=new Probe();liveRuntime.Add(counter,0,0,"player");
        var savedCount=counter.InstanceTotal("item");liveCount=1;liveRuntime.Tick(.1f,Array.Empty<KeyTransition>());
        Check(savedCount==2 && counter.InstanceTotal("item")==1,"InstanceTotal reads current count while saved values remain snapshots");
        var speedPaths=new ScriptRuntime {PathResolver=name=>new PathDefinition(new[]{new PathPoint(0,0),new PathPoint(100,0,50)})};var speedWalker=new Probe();speedPaths.Add(speedWalker,0,0,"walker");speedWalker.AssignPath("route",10);speedPaths.Tick(1,Array.Empty<KeyTransition>());Check(Math.Abs(speedWalker.x-5)<.001,"path point percentage affects actual travel speed");
        var paths=new ScriptRuntime {PathResolver=name=>new PathDefinition(new[]{new PathPoint(0,0),new PathPoint(10,0),new PathPoint(10,10)})};
        var walker=new Probe();paths.Add(walker,80,80,"walker");walker.AssignPath("route",10,1);
        Check(walker.X==0 && walker.Y==0,"AssignPath starts at one-based control point");
        paths.Tick(1.5f,Array.Empty<KeyTransition>());Check(walker.X==10 && Math.Abs(walker.Y-5)<.001,"path spends remaining frame time across corners");
        walker.PathSpeed=20;paths.Tick(.1f,Array.Empty<KeyTransition>());Check(Math.Abs(walker.Y-7)<.001,"PathSpeed overrides assigned speed without restarting");
        walker.AssignPath("route",10,2);paths.Tick(.5f,Array.Empty<KeyTransition>());
        walker.PathTravelPause();paths.Tick(.5f,Array.Empty<KeyTransition>());
        Check(walker.PathPaused && walker.PathRunning && walker.Y==5 && walker.PathSpeed==10,"path pause preserves route, speed and position");
        walker.PathTravelContinue();Check(!walker.PathPaused,"path continue clears pause");
        paths.Tick(.1f,Array.Empty<KeyTransition>());Check(Math.Abs(walker.Y-6)<.001,"path continues from current point");
        walker.AssignPath("route",10,2);paths.Tick(.5f,Array.Empty<KeyTransition>());
        walker.PathSpeed=0;paths.Tick(1,Array.Empty<KeyTransition>());Check(walker.Y==5,"PathSpeed zero pauses");
        walker.PathSpeed=10;paths.Tick(1,Array.Empty<KeyTransition>());Check(walker.Y==10 && walker.PathFinished && !walker.PathRunning,"path clamps and finishes");
        walker.AssignPath("route",-10);paths.Tick(.5f,Array.Empty<KeyTransition>());Check(walker.X==10 && walker.Y==5,"negative speed starts at end and reverses");
        walker.AssignPath("route",10,2);paths.Tick(.5f,Array.Empty<KeyTransition>());Check(walker.X==10 && walker.Y==5,"explicit start point");
        walker.PathEnd=PathEndAction.Reverse;walker.AssignPath("route",10,1);paths.Tick(2.5f,Array.Empty<KeyTransition>());Check(walker.X==10 && walker.Y==5 && walker.PathRunning,"reverse end behavior");
        walker.PathEnd=PathEndAction.Restart;walker.AssignPath("route",10,1);paths.Tick(2.5f,Array.Empty<KeyTransition>());Check(walker.X==5 && walker.Y==0,"restart end behavior");
        walker.PathEnd=PathEndAction.Continue;walker.AssignPath("route",10,1);paths.Tick(2.5f,Array.Empty<KeyTransition>());Check(walker.X==15 && walker.Y==10,"continue from current endpoint");
        walker.PathExit("other");Check(walker.PathRunning,"PathExit ignores another path name");
        float exitX=walker.X,exitY=walker.Y;walker.PathExit("route");Check(!walker.PathRunning && walker.Speed==0 && walker.X==exitX && walker.Y==exitY,"PathExit stops at current position");
        bool badPoint=false;try{walker.AssignPath("route",10,99);}catch(ArgumentOutOfRangeException){badPoint=true;}Check(badPoint,"invalid path start rejected");
        var curve=new PathDefinition(new[]{new PathPoint(0,0),new PathPoint(10,20),new PathPoint(20,0)},true,true,20,20);
        var curved=new ScriptRuntime{PathResolver=name=>curve};var follower=new Probe();curved.Add(follower,0,0);follower.AssignPath("curve",10,1);
        for(int i=0;i<100;i++){curved.Tick(.1f,Array.Empty<KeyTransition>());Check(follower.X>=0&&follower.X<=20&&follower.Y>=0&&follower.Y<=20,"smooth path stays inside Level");}
        Check(follower.PathFinished,"closed smooth path completes one circuit");
        walker.PathEnd=PathEndAction.Stop;walker.AssignPath("route",10,1);paths.Tick(.5f,Array.Empty<KeyTransition>());walker.PathSpeed=-20;paths.Tick(.1f,Array.Empty<KeyTransition>());Check(Math.Abs(walker.X-3)<.001,"PathSpeed sign reverses immediately");
        walker.AssignPath("route",10,1);walker.Speed=1000;paths.Tick(.1f,Array.Empty<KeyTransition>());Check(Math.Abs(walker.X-1)<.001,"normal speed does not override PathSpeed");
        var pathFolder=System.IO.Path.Combine(System.IO.Path.GetTempPath(),"blastgfx-path-"+Guid.NewGuid());
        Directory.CreateDirectory(System.IO.Path.Combine(pathFolder,"Resources","Paths"));Directory.CreateDirectory(System.IO.Path.Combine(pathFolder,"Resources","Levels"));
        File.WriteAllText(System.IO.Path.Combine(pathFolder,"Resources","Levels","level.ini"),"[Settings]\nWidth (pixels)=100\nHeight (pixels)=100\n");
        File.WriteAllText(System.IO.Path.Combine(pathFolder,"Resources","Paths","route.ini"),"[Settings]\nLevel=level\nCount=2\nClosed=false\nSmooth=false\n[Point 1]\nX=0\nY=0\n[Point 2]\nX=100\nY=100\n");
        var loadedPath=PathDefinition.Load(pathFolder,"level","route");Check(loadedPath.Points.Count==2,"saved path format loads");
        bool wrongLevel=false;try{PathDefinition.Load(pathFolder,"other","route");}catch(InvalidOperationException){wrongLevel=true;}Check(wrongLevel,"path is scoped to selected Level");
        File.WriteAllText(System.IO.Path.Combine(pathFolder,"Resources","Levels","level.ini"),"[Settings]\nWidth (pixels)=50\nHeight (pixels)=50\n");
        bool outside=false;try{PathDefinition.Load(pathFolder,"level","route");}catch(InvalidDataException){outside=true;}Check(outside,"changed Level bounds are revalidated");Directory.Delete(pathFolder,true);
        Console.WriteLine($"PASS: {count} scripting checks");
    }
}
sealed class Probe : EntityScript
{
    public int Creates; public float CreatedX;
    public readonly List<string> Events = new();
    public override void OnCreate() { Creates++; CreatedX=X; }
    public override void OnStep() => Events.Add("step");
    public override void OnKeyPressed(Key k) => Events.Add("press:"+k);
    public override void OnKeyHeld(Key k) => Events.Add("hold:"+k);
    public override void OnKeyReleased(Key k) => Events.Add("release:"+k);
    public override void OnKeyTapped(Key k) => Events.Add("tap:"+k);
}

sealed class TimerProbe : EntityScript
{
    public List<string> Fired=new();
    public bool Repeat, SetFromStep;
    public override void OnTimer(string name)
    {
        Fired.Add(name);
        if(name=="repeat" && Repeat) SetTimer("repeat",.1);
        if(name=="a") CancelTimer("b");
    }
    public override void OnStep()
    {
        if(SetFromStep) { SetFromStep=false; SetTimer("fromStep",.125); }
    }
}

sealed class CountdownProbe : EntityScript {
    public BlastGFX.Timer t=1;
    public bool Count=true;
    public override void OnStep() { if(Count) t--; }
}

sealed class ReferenceProbe : EntityScript {
    public EntityScript? Target;public int Created;
    public override void OnCreate(){Created++;Target=this.FindEntity("enemy");}
}

sealed class MathLevelProbe : LevelScript {public double Result;public MathLevelProbe(){var x=this.Sqrt(this.Sqr(3)+this.Sqr(4));Result=x;}}

sealed class StringLevelProbe : LevelScript {public string Text;public StringLevelProbe(){Text=this.stringUpper("abc");}}

sealed class LifetimeProbe : EntityScript {public int Steps;public override void OnStep(){Steps++;}}

sealed class ArrayQueryProbe : EntityScript {public int hitPoints;}

sealed class GameEndProbe : EntityScript {public override void OnStep(){this.speed=50;this.gameEnd();}}
