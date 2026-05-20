using System;
using NUnit.Framework;
using Moq;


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
            var mock = new Mock<Sensor>();
            mock.Setup(p => p.popNextPressurePsiValue()).Returns(pressure);
            Alarm alarm = new Alarm(mock.Object);
            // Act
            alarm.check();
            // Assert
            Assert.That(expectedAlarmState, Is.EqualTo(alarm.isAlarmOn()));
        }

        [Test]
        public void Verify_PopNextPressurePsiValue_CalledOnce()
        {
            // Arrange
            double pressure = 20.0;
            var mock = new Mock<Sensor>();
            mock.Setup(p => p.popNextPressurePsiValue()).Returns(pressure);
            Alarm alarm = new Alarm(mock.Object);
            // Act
            alarm.check();
            // Assert
            mock.Verify(m => m.popNextPressurePsiValue(), Times.Once());
        }

        [Test]
        public void Verify_SensorConstructor_CalledOnce()
        {
            // Arrange
            var mock = new Mock<Sensor>();
            Alarm alarm = new Alarm(mock.Object);
            // Act
            // Assert
            mock.Verify(m => m.test(), Times.Once());
        }


    }
}