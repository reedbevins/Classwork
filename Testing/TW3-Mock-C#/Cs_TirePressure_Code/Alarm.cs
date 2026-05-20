// Note:  don't change this file except to support Dependency Injection.

public class Alarm
{
    private const double LowPressureThreshold = 17;
    private const double HighPressureThreshold = 21;

    private Sensor sensor;   // Sensor instance created in Alarm constructor
    private bool alarmOn;


    public Alarm()  // default constructor
    {
        sensor = new Sensor(); // instantiate sensor class
        alarmOn = false;
    }

    public Alarm(Sensor sensor)
    {
        this.sensor = sensor;
        alarmOn = false;
    }


    public void check()
    {
        double psiPressureValue = sensor.popNextPressurePsiValue();
        alarmOn = false;

        if (psiPressureValue < LowPressureThreshold || HighPressureThreshold < psiPressureValue)
        {
            alarmOn = true;
        }
    }

    public bool isAlarmOn() { return alarmOn; }

}

