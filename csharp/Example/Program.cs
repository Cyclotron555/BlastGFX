using BlastGFX;

using var engine = new Engine("BlastGFX Engine — C#", 960, 600);
while (engine.Update())
{
    // Your game logic will go here.
    Thread.Sleep(16);
}
