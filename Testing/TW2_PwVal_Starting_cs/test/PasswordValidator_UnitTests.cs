using NUnit.Framework;

namespace PasswordValidator_UnitTests
{
    public class Tests
    {
        [SetUp]
        public void Setup()
        {
        }

        // [TestCase(, )]


        [TestCase("",false)]
        [TestCase(null, false)]
        [TestCase("abcd", false)]
        [TestCase("aaaaaaaaaaaaaaaaa", false)]
        [TestCase("testval", false)]
        [TestCase("testval1", false)]
        [TestCase("TestVal1", true)]
        public void validatePasswordTest(string password, bool expectedResult)
        {
            PasswordValidator pwd = new PasswordValidator();            
            NUnit.Framework.Assert.AreEqual(expectedResult, pwd.validatePassword(password), $"pwd should {(expectedResult ? "pass" : "fail")}");
        }

        //[Test]
        //public void validatePassword_invalid_badPassword()
        //{
        //    PasswordValidator pwd = new PasswordValidator();            
        //    NUnit.Framework.Assert.False(pwd.validatePassword("abcd"),"pwd should fail multiple rules");
        //}
    }
}