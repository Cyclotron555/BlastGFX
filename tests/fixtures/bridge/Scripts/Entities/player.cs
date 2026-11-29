using BlastGFX;
namespace Game.Entities;
public class Entity_player : EntityScript {
 public override void OnCreate(){AnimationSpeed(.5);Scale(.75);}
 public override void OnStep(){
  SpeedX=(KeyDown(Key.Right)?200:0)-(KeyDown(Key.Left)?200:0);
  SpeedY=(KeyDown(Key.Down)?200:0)-(KeyDown(Key.Up)?200:0);
 }
}
