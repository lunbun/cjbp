import java.util.ArrayList;
import java.util.List;

public class ComplexLongMethodTest {
    private int state_;
    private long counter_;
    private String name_;

    public ComplexLongMethodTest(int state, String name) {
        state_ = state;
        name_ = name;
        counter_ = 0L;
    }

    public int helper(int x) {
        return (x * 31) ^ (x >>> 3);
    }

    public static int staticHelper(int a, int b) {
        return (a + 7) * (b - 3);
    }

    public int extremelyLongAndComplexMethod(int seed, int[] values, String text) {
        int result = seed;
        int checksum = 0;
        int branchScore = 0;
        int rolling = 1;
        long total = 0L;
        boolean seenEven = false;
        boolean seenOdd = false;
        boolean toggled = false;
        String localText = text == null ? "" : text;
        List<Integer> history = new ArrayList<>();

        if (values == null) {
            values = new int[] {1, 2, 3, 4, 5};
        }

        for (int i = 0; i < localText.length(); ++i) {
            char c = localText.charAt(i);
            checksum += c;
            rolling = rolling * 33 + c;

            if (Character.isDigit(c)) {
                result += c - '0';
                branchScore += 5;
            } else if (Character.isUpperCase(c)) {
                result ^= c;
                branchScore += 3;
            } else if (Character.isLowerCase(c)) {
                result -= c;
                branchScore += 2;
            } else {
                result += i;
                branchScore += 1;
            }

            switch (c % 7) {
                case 0:
                    result += 11;
                    break;
                case 1:
                    result -= 13;
                    break;
                case 2:
                    result ^= 17;
                    break;
                case 3:
                    result += helper(c);
                    break;
                case 4:
                    result -= helper(i + c);
                    break;
                case 5:
                    result ^= staticHelper(i, c);
                    break;
                default:
                    result += c * i;
                    break;
            }
        }

        outer:
        for (int i = 0; i < values.length; ++i) {
            int v = values[i];
            total += v;
            history.add(v);

            if ((v & 1) == 0) {
                seenEven = true;
                result += v;
            } else {
                seenOdd = true;
                result -= v;
            }

            for (int j = 0; j < 5; ++j) {
                int mixed = v * (j + 1) + i - j;
                checksum ^= mixed;
                rolling += mixed;

                if (mixed % 19 == 0) {
                    result += mixed / 19;
                    continue;
                }

                if (mixed % 23 == 0) {
                    result -= mixed / 23;
                    break;
                }

                if (mixed % 29 == 0 && i > 2) {
                    branchScore += 29;
                    break outer;
                }

                switch ((mixed ^ result) & 15) {
                    case 0:
                    case 1:
                        result += j;
                        break;
                    case 2:
                    case 3:
                        result -= j;
                        break;
                    case 4:
                        result ^= mixed;
                        break;
                    case 5:
                        result += helper(mixed);
                        break;
                    case 6:
                        result -= helper(mixed / 2 + 1);
                        break;
                    case 7:
                        result += staticHelper(mixed, j + 7);
                        break;
                    case 8:
                        result -= staticHelper(j + 11, mixed);
                        break;
                    default:
                        result += (mixed % 7) - (j % 3);
                        break;
                }
            }
        }

        if (seenEven && seenOdd) {
            result += 100;
        } else if (seenEven) {
            result += 50;
        } else if (seenOdd) {
            result -= 50;
        } else {
            result = 0;
        }

        for (int i = 0; i < history.size(); ++i) {
            int value = history.get(i);
            if (i % 3 == 0) {
                result += value * i;
            } else if (i % 3 == 1) {
                result -= value + i;
            } else {
                result ^= (value << (i % 5));
            }

            if (value < 0) {
                result += -value;
            } else if (value == 0) {
                result += 7;
            } else if (value < 10) {
                result -= 3;
            } else if (value < 100) {
                result += 9;
            } else {
                result ^= 0x55AA;
            }
        }

        try {
            if (localText.isEmpty()) {
                throw new IllegalArgumentException("text");
            }

            if (values.length > 1000) {
                throw new IllegalStateException("too many values");
            }

            for (int i = 0; i < values.length; ++i) {
                int v = values[i];

                if (v == 0) {
                    result += 1;
                } else if (v == 1) {
                    result += 2;
                } else if (v == 2) {
                    result += 3;
                } else if (v == 3) {
                    result += 4;
                } else if (v == 4) {
                    result += 5;
                } else if (v == 5) {
                    result += 6;
                } else {
                    result += v % 10;
                }

                if (i > 0) {
                    int diff = values[i] - values[i - 1];
                    if (diff > 100) {
                        result -= diff;
                    } else if (diff > 10) {
                        result += diff;
                    } else if (diff > 0) {
                        result ^= diff;
                    } else if (diff == 0) {
                        result += 8;
                    } else if (diff > -10) {
                        result -= 8;
                    } else {
                        result ^= -diff;
                    }
                }
            }
        } catch (IllegalArgumentException e) {
            result -= 101;
            branchScore += 7;
        } catch (IllegalStateException e) {
            result ^= 0x1234;
            branchScore += 11;
        } finally {
            result += 1;
            checksum ^= 0x55;
        }

        int index = 0;
        while (index < values.length) {
            int v = values[index];
            result += (v * (index + 3));
            if ((index & 1) == 0) {
                result ^= index;
            } else {
                result -= index;
            }
            if (v % 7 == 0) {
                toggled = !toggled;
            }
            ++index;
        }

        int guard = 0;
        do {
            result += guard;
            if ((guard & 1) == 0) {
                result ^= (guard << 2);
            } else {
                result -= guard * 3;
            }
            ++guard;
        } while (guard < 12);

        for (int a = 0; a < 8; ++a) {
            for (int b = 0; b < 6; ++b) {
                int z = a * 10 + b + result;
                switch ((a + b) % 6) {
                    case 0:
                        result += z % 17;
                        break;
                    case 1:
                        result -= z % 19;
                        break;
                    case 2:
                        result ^= z;
                        break;
                    case 3:
                        result += helper(z);
                        break;
                    case 4:
                        result -= helper(z / 2 + 9);
                        break;
                    default:
                        result += staticHelper(a + 1, b + 2);
                        break;
                }

                if ((z & 3) == 0) {
                    branchScore += 2;
                } else if ((z & 3) == 1) {
                    branchScore += 3;
                } else if ((z & 3) == 2) {
                    branchScore += 5;
                } else {
                    branchScore += 7;
                }
            }
        }

        for (int i = 0; i < localText.length(); ++i) {
            char c = localText.charAt(i);
            if ("aeiouAEIOU".indexOf(c) >= 0) {
                result += 13;
            } else if (Character.isWhitespace(c)) {
                result -= 7;
            } else if (Character.isLetter(c)) {
                result ^= c * 3;
            } else {
                result += i * i;
            }
        }

        if (toggled) {
            result = ~result;
        }

        if (name_ != null) {
            for (int i = 0; i < name_.length(); ++i) {
                result += name_.charAt(i) * (i + 1);
            }
        }

        if (branchScore > 500) {
            result += 1000;
        } else if (branchScore > 250) {
            result += 500;
        } else if (branchScore > 100) {
            result += 250;
        } else if (branchScore > 50) {
            result += 125;
        } else {
            result -= 25;
        }

        result += checksum;
        result ^= rolling;
        result += (int) (total ^ (total >>> 32));
        result += (int) (counter_ & 0xFFFF);
        result += state_;

        counter_ += result;
        state_ = result ^ branchScore;

        return result;
    }

    public static void main(String[] args) {
        ComplexLongMethodTest test = new ComplexLongMethodTest(17, "parser");
        int[] values = {
            4, 8, 15, 16, 23, 42, -7, 0, 99, 128, 256, 3, 5, 7, 11
        };
        System.out.println(test.extremelyLongAndComplexMethod(123, values, "AbC123_xYz!"));
    }
}
