using NUnit.Framework;
using System;

namespace NUnit_TriangleType_Tests
{
    public class Tests
    {
        [SetUp]
        public void Setup()
        {
        }

        /**
          * Test case for valid scalene triangle.
          * 
          * (1) Do you have a test case that represents a valid scalene triangle? (Note that test
          * cases such as 1, 2, 3 and 2, 5, 10 do not warrant a "yes" answer because there does not exist
          * a triangle having these dimensions.)
        */
        [Test]
        public void classify_AsScalene_WhenTheThreeSidesAreDifferent()
        {
            Assert.AreEqual(TriangleType.SCALENE, TriangleTypeClassifier.classify(3, 4, 5));
        }

        /**
         * Test case for valid equilateral triangle.
         * 
         * (2) Do you have a test case that represents a valid equilateral triangle?
         */
        [Test]
        public void classify_AsEquilateral_WhenTheThreeSidesAreEqual()
        {
            Assert.AreEqual(TriangleType.EQUILATERAL, TriangleTypeClassifier.classify(1, 1, 1));
        }
        /**
         * Test cases for valid isosceles triangles.
         * 
         * (3) Do you have a test case that represents a valid isosceles triangle? (Note that a
         * test case representing 2, 2, 4 would not count because it is not a valid triangle)
         * (4) Do you have at least three test cases that represent valid isosceles triangles
         * such that you have tried all three permutations of two equal sides (such as, 3, 3, 4; 3, 4,
         * 3; and 4, 3, 3)?
         */
        [TestCase(1, 2, 2)]
        [TestCase(2, 1, 2)]
        [TestCase(2, 2, 1)]
        public void classify_AsIsosceles_WhenTwoSidesAreEqual(int val1, int val2, int val3)
        {
            Assert.AreEqual(TriangleType.ISOSCELES, TriangleTypeClassifier.classify(val1, val2, val3));
        }

        /**
         * Test cases for invalid triangles with a zero side length.
         * (5) Do you have a test case in which one side has a zero value?
         * (11) Do you have a test case in which all sides are zero (0, 0, 0)?
         */
        [TestCase(1, 1, 0)]
        [TestCase(1, 0, 1)]
        [TestCase(0, 1, 1)]
        [TestCase(0, 0, 0)]
        public void classify_AsInvalid_WhenAnySideIsZero(int val1, int val2, int val3)
        {
            Assert.AreEqual(TriangleType.INVALID, TriangleTypeClassifier.classify(val1, val2, val3));
        }

        /**
         * Test cases for invalid triangles with a negative side length.
         * 
         * <i>(6) Do you have a test case in which one side has a negative value?</i>
         */
        [TestCase(1, 1, -1)]
        [TestCase(1, -1, 1)]
        [TestCase(-1, 1, 1)]
        [TestCase(-1, -1, -1)]
        public void classify_AsInvalid_WhenAnySideIsNegative(int val1, int val2, int val3)
        {
            Assert.AreEqual(TriangleType.INVALID, TriangleTypeClassifier.classify(val1, val2, val3));
        }

        /**
         * Test cases for invalid triangles with the sum of two sides equal to the third.
         * (7) Do you have a test case with three integers greater than zero such that the sum of
         * two of the numbers is equal to the third? (That is, if the program said that 1, 2, 3
         * represents a scalene triangle, it would contain a bug.)
         * (8) Do you have at least three test cases in category (7) such that you have tried all
         * three permutations where the length of one side is equal to the sum of the lengths of the
         * other two sides (for example, 1, 2, 3; 1, 3, 2; and 3, 1, 2)?
         */
        [TestCase(1, 2, 3)]
        [TestCase(2, 1, 3)]
        [TestCase(3, 2, 1)]
        public void classify_AsInvalid_WhenTheSumOfTwoSidesIsEqualToTheThird(int val1, int val2, int val3)
        {
            Assert.AreEqual(TriangleType.INVALID, TriangleTypeClassifier.classify(val1, val2, val3));
        }

        /**
         * Test cases for invalid triangles with the sum of two sides less than the third.
         * 
         * (9) Do you have a test case with three integers greater than zero such that the sum of
         * two of the numbers is less than the third (such as 1, 2, 4 or 12,15,30)?
         * (10) Do you have at least three test cases in category 9 such that you have tried all
         * three permutations (for example, 1, 2, 4; 1, 4, 2; and 4, 1, 2)?
         */
        [TestCase(1, 2, 4)]
        [TestCase(2, 1, 4)]
        [TestCase(4, 2, 1)]
        public void classify_AsInvalid_WhenTheSumOfTwoSidesIsLessThanTheThird(int val1, int val2, int val3)
        {
            Assert.AreEqual(TriangleType.INVALID, TriangleTypeClassifier.classify(val1, val2, val3));
        }


        [Test]
        public void classify_Invalid_WhenMaxIntThrowException()
        {
            Assert.Throws<InvalidOperationException>(() => TriangleTypeClassifier.classify(int.MaxValue, 1, 1));
        }



    }
}