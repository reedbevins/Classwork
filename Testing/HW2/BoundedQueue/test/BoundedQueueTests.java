import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import java.util.Arrays;


public class BoundedQueueTests {

    @Test
    public void BoundedQueue_InvalidInput_ExpectIllegalArgumentException() {
        Assertions.assertThrows(IllegalArgumentException.class, () -> new BoundedQueue(-1));
    }


    //region Enqueue
    @ParameterizedTest
    @CsvSource({"'1', 1, '[1]'",
                "'1,2,3', 3, '[1, 2, 3]'",
                "'hello,world', 2, '[hello, world]'"})
    public void EnQueue_Valid_ExpectStringOfValues(String input, int size, String expected){
        BoundedQueue sut = new BoundedQueue(size);

        Object[] values = input.split(",");

        for (Object o : values) {
            sut.enQueue(o);
        }
        Assertions.assertEquals(expected, sut.toString());
    }

    @Test
    public void EnQueue_InvalidInput_ExpectNullPointerException() {
        BoundedQueue sut = new BoundedQueue(1);

        Object value = null;

        Assertions.assertThrows(NullPointerException.class, () -> sut.enQueue(value));
    }

    @Test
    public void EnQueue_InvalidInput_ExpectIllegalStateException() {
        BoundedQueue sut = new BoundedQueue(1);

        sut.enQueue(1);

        Assertions.assertThrows(IllegalStateException.class, () -> sut.enQueue(2));
    }
    //endregion

    //region Dequeue
    @ParameterizedTest
    @CsvSource({"'1', 1, '[]'",
            "'1,2,3', 3, '[2, 3]'",
            "'hello,world', 2, '[world]'"})
    public void DeQueue_Valid_ExpectStringOfValues(String input, int size, String expected){
        BoundedQueue sut = new BoundedQueue(size);

        Object[] values = input.split(",");

        for (Object o : values) {
            sut.enQueue(o);
        }

        sut.deQueue();

        Assertions.assertEquals(expected, sut.toString());
    }

    @Test
    public void DeQueue_InvalidInput_ExpectIllegalStateException() {
        BoundedQueue sut = new BoundedQueue(1);

        Assertions.assertThrows(IllegalStateException.class, () -> sut.deQueue());
    }
    //endregion

    @Test
    public void IsEmpty_ValidInput_ExpectTrue() {
        BoundedQueue sut = new BoundedQueue(1);

        boolean expected = true;

        Assertions.assertEquals(expected, sut.isEmpty());
    }

    @Test
    public void IsEmpty_InvalidInput_ExpectFalse() {
        BoundedQueue sut = new BoundedQueue(1);

        sut.enQueue(1);

        boolean expected = false;

        Assertions.assertEquals(expected, sut.isEmpty());
    }

    @Test
    public void IsFull_ValidInput_ExpectTrue() {
        BoundedQueue sut = new BoundedQueue(1);

        sut.enQueue(1);

        boolean expected = true;

        Assertions.assertEquals(expected, sut.isFull());
    }

    @Test
    public void IsFull_InvalidInput_ExpectFalse() {
        BoundedQueue sut = new BoundedQueue(1);

        boolean expected = false;

        Assertions.assertEquals(expected, sut.isFull());
    }
}
