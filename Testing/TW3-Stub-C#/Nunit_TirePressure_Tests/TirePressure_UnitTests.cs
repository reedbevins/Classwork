using System;
using System.Linq.Expressions;
using NUnit.Framework;


namespace Nunit_TirePressure_Tests
{
    public class Tests
    {
        [SetUp]
        public void Setup()
        {
        }

        [TestCase(16.99, true)]
        [TestCase(20.0, false)]
        [TestCase(21.01, true)]
        [TestCase(17.0, false)]
        [TestCase(21.0, false)]
        public void checkTest(double pressure, bool expectedAlarmState)
        {
            // Arrange
            Alarm alarm = new Alarm(new SensorStub(pressure));
            // Act
            alarm.check();
            // Assert
            Assert.That(expectedAlarmState, Is.EqualTo(alarm.isAlarmOn()));
        }


    }
}