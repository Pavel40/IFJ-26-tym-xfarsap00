import ifj26.*

def inc(x: Int): Int = x + 1
def mul(a: Int, b: Int): Int = a * b

@main def main(): Unit =
  print(mul(inc(4), inc(strLength("abc"))))
