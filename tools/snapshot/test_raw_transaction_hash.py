import unittest
from raw_transaction_hash import transaction_hash
class Tests(unittest.TestCase):
 def test_known_vectors(self):
  for data,expected in [(b"","c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470"),(b"abc","4e03657aea45a94fc7d47ba826c8d667c0d1e6e33a64a036ec44f58fa12d6c45")]:
   self.assertEqual(transaction_hash(data).hex(),expected)
if __name__=="__main__":unittest.main()
