import ifj26.*

def square(x: Int): Int = x * x

@main def main(): Unit =
  val n = readInt()
  val nums = List.range(1, n + 1)
  var total = 0
  for
    x <- nums
    if x != 3
  do
    total = total + square(x)
  val big = total > 20 && n < 10
  print(s"n=$n total=$total big=$big")
