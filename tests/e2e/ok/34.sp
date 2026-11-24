import ifj26.*

def combine(a: Int, b: Int): Int = a * 10 + b

@main def main(): Unit =
  print(combine(readInt(), readInt()))
