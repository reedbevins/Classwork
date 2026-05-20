using System;
using System.Dynamic;

public class Sensor
    {
    //
    // The reading of the pressure value from the sensor is simulated using Random 
    //     in this implementation.
    // The focus of the exercise is refactoring this class to use a "real" implementation
    //     e.g. (PressureSensor) and a "test double" implementation (e.g. a mock object).
    //

        public Sensor() { test(); }
        
        public virtual void test() { }

        const double Offset = 15.0;

        public virtual double popNextPressurePsiValue()
        {
            double pressureTelemetryValue = samplePressure();
            return Offset + pressureTelemetryValue;
        }

        private double samplePressure()
        {
            // placeholder implementation that simulates a real hardware sensor in a real tire
            Random basicRandomNumbersGenerator = new Random(); // default seed, based on system clock
            // produce random number between min and max.
            //    Note that this value Will be added to OFFSET in popNextPressurePsiValue()
            double minRange = 0.0;
            double maxRange = 9.0;
            double pressureTelemetryValue = basicRandomNumbersGenerator.NextDouble() * (maxRange - minRange) + minRange;
            return pressureTelemetryValue;
        }
    }
