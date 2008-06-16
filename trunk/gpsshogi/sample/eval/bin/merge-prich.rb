#! /usr/bin/env ruby

if ARGV.length != 1 then
  $stderr.puts 'Usage: ./merge-prich.rb info.txt'
  exit(1)
end

File.open(ARGV[0]) {|f|
  mode = ''
  while l = f.gets
    l.chomp!

    if l =~ /^#\*\s+([a-z]+)$/ then
      mode = $1
    elsif l =~ /^#/ then
      next
    else
      eval_type, num = l.split
      num = num.to_i
      valid_file_found = false
      filename = File.join(mode, "#{eval_type}.txt")
      if File.exists?(filename) then
        File.open(filename) {|eval|
          content = eval.readlines
          if content.length == num then
            puts content
            valid_file_found = true
          end
        }
      end
      if !valid_file_found then
        $stderr.puts "#{filename} not found"
        0.upto(num - 1) {|i|
          puts 0
        }
      end
    end
  end
}
