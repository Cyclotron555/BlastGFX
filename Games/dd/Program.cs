using BlastGFX;

using var engine = new Engine("BlastGFX Game", 960, 600);
while (engine.Update())
{
    // Your game code goes here.
    Thread.Sleep(16);
}
