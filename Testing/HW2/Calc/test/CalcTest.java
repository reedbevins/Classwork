// Introduction to Software Testing
// Authors: Paul Ammann & Jeff Offutt
// Chapter 3; page ??
// JUnit for Calc.java

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

public class CalcTest
{
   @Test
   public void testAdd()
   {

      Assertions.assertTrue (5 == Calc.add (2, 3),"Calc sum incorrect");
   }

   @Test
   public void testSub()
   {

      Assertions.assertTrue (-1 == Calc.sub (2, 3),"Calc sub incorrect");
   }

   @Test
   public void testMult()
   {

      Assertions.assertTrue (6.2 == Calc.mult (2, 3.1),"Calc mult incorrect");
   }

   @Test
   public void testDiv()
   {

      Assertions.assertTrue (2 == Calc.div (5, 2.5),"Calc div incorrect");
   }
}
