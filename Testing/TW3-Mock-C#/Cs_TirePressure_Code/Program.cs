using System;

    class Program
    {
        static void Main()
        {
			Console.WriteLine("Starting Tire Pressure main program  C#...");
			Console.WriteLine("   Using PressureSensor class, with random pressures generated.\n");

			Alarm alarm = new();

			for (int i = 1; i <= 15; i++)
			{
				alarm.check();
				string errString = "";
				// string errString = String.Format("\tpressure = {0:0.00}\t alarm ON = {1}", 
				//	alarm.getPressure(),
				//	alarm.isAlarmOn());
				Console.WriteLine(errString);
			}

			Console.WriteLine("\nExiting main program...");
		}
    }
