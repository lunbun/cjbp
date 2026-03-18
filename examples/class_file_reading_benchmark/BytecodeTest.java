package test;

import java.util.*;
import java.io.Serializable;

public class BytecodeTest<T extends Number> implements Serializable {

    // Fields
    private int intField = 42;
    public static final String CONST = "Hello";
    protected List<T> list = new ArrayList<>();

    // Constructors
    public BytecodeTest() {}

    public BytecodeTest(int value) {
        this.intField = value;
    }

    // Method overloading
    public int add(int a, int b) {
        return a + b;
    }

    public double add(double a, double b) {
        return a + b;
    }

    // Generic method
    public <E> E identity(E value) {
        return value;
    }

    // Control flow (loops + branches)
    public int compute(int x) {
        int result = 0;
        for (int i = 0; i < x; i++) {
            if (i % 2 == 0) {
                result += i;
            } else {
                result -= i;
            }
        }
        return result;
    }

    // Exception handling
    public void risky() throws Exception {
        try {
            if (intField < 0) {
                throw new Exception("negative");
            }
        } catch (Exception e) {
            System.out.println(e.getMessage());
            throw e;
        } finally {
            System.out.println("finally");
        }
    }

    // Lambda (invokedynamic)
    public int lambdaExample() {
        List<Integer> nums = Arrays.asList(1, 2, 3);
        return nums.stream().map(x -> x * 2).reduce(0, Integer::sum);
    }

    // Interface usage via standard library (no custom interface)
    public int applyFunction(int x) {
        return java.util.function.Function
            .<Integer>identity()
            .apply(x);
    }

    // Switch (tableswitch/lookupswitch)
    public String switchTest(int x) {
        switch (x) {
            case 1: return "one";
            case 2: return "two";
            case 10: return "ten";
            default: return "other";
        }
    }

    // Static method
    public static int staticMethod(int x) {
        return x * 2;
    }

    // Main method
    public static void main(String[] args) {
        BytecodeTest<Integer> test = new BytecodeTest<>(5);

        System.out.println(test.add(2, 3));
        System.out.println(test.compute(10));
        System.out.println(test.lambdaExample());
        System.out.println(staticMethod(7));
    }
}