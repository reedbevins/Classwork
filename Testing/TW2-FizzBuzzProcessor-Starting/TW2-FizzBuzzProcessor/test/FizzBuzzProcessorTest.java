import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

public class FizzBuzzProcessorTest {
	@ParameterizedTest
	@CsvSource({"1,'1'", "2,'2'", "3,'Fizz'", "5,'Buzz'", "15,'FizzBuzz'", "100,'Buzz'"})
	public void FizzBuzz_NormalCaseNumbers_expectEchoOfNumber(int input, String expected) {
		Assertions.assertEquals(expected, FizzBuzzProcessor.convert(input));
	}

	@Test
	public void FizzBuzz_InvalidInput_expectIllegalArgumentException() {
		Assertions.assertThrows(IllegalArgumentException.class, () -> FizzBuzzProcessor.convert(0));
	}

	@Test
	public void FizzBuzz_InvalidInput_maincoverage() {
		FizzBuzzProcessor.main(null);
	}
}