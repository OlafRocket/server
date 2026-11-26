package My::Suite::Lang_test;

@ISA = qw(My::Suite);

return "No LANG_TEST plugin" unless $ENV{LANG_TEST_SO};

sub is_default { 1 }

bless { };
