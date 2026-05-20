// import jdk.nashorn.internal.runtime.regexp.joni.exception.ValueException;

public class FizzBuzzProcessor {
    public static void main(String[] args) {
        for (int i = 1; i <= 100; i++) {
            System.out.println(convert(i));
        }
    }

    public static String convert(int fizzBuzz) throws IllegalArgumentException {
        if (fizzBuzz <= 0) {
            throw new IllegalArgumentException("Input must be greater than 0");
        }
        if (fizzBuzz % 15 == 0) {
            return "FizzBuzz";
        }
        if (fizzBuzz % 3 == 0) {
            return "Fizz";
        }
        if (fizzBuzz % 5 == 0) {
            return "Buzz";
        }
        return String.valueOf(fizzBuzz);
    }
}