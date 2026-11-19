import ifj26.*

def inc(value: Int): Int =
  value = value + 1
  value

@main def main(): Unit =
  val r = inc(1)
  print(r)
