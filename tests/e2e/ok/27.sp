import ifj26.*

def firstOver(limit: Int): Int =
  var i = 1
  while i < 100 do
    if i * i > limit then
      return i
    else
      ()
    i = i + 1
  return 0

@main def main(): Unit =
  val r = firstOver(50)
  print(r)
