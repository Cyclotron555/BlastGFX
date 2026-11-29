using BlastGFX;

using var world = new PhysicsWorld2D();
world.AddBox(x: 0, y: -0.5f, width: 10, height: 1, dynamic: false); // Ground
var box = world.AddBox(x: 0, y: 5, width: 1, height: 1);

// Simulate three seconds at 60 updates per second.
Console.WriteLine($"Starting height: {box.Position.Y:F2} m");
for (int i = 0; i < 180; i++) world.Step(1f / 60f);
float finalHeight = box.Position.Y;
Console.WriteLine($"Final height: {finalHeight:F2} m");
if (finalHeight < 0.45f || finalHeight > 0.6f)
    throw new Exception("The box did not settle on the ground as expected.");
Console.WriteLine("Gravity and ground collision work.");
