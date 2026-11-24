import ifj26.*

@main def main(): Unit =
  val r = ping(5, 0)
  print(r)

def ping(n: Int, acc: Int): Int =
  if n <= 0 then
    return acc
  else
    val m = n - 1
    val a = acc + 1
    return pong(m, a)

def pong(n: Int, acc: Int): Int =
  if n <= 0 then
    return acc
  else
    val m = n - 1
    val a = acc + 1
    return ping(m, a)
