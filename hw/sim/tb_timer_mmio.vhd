library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_timer_mmio is
end entity;

architecture sim of tb_timer_mmio is
  signal clk      : std_logic := '0';
  signal rst      : std_logic := '1';
  signal addr     : std_logic_vector(31 downto 0) := x"20000020";
  signal re       : std_logic := '0';
  signal we       : std_logic := '0';
  signal wdata    : std_logic_vector(31 downto 0) := (others => '0');
  signal rdata    : std_logic_vector(31 downto 0);
  signal cycles_o : std_logic_vector(31 downto 0);
begin
  clk <= not clk after 20 ns; -- 25 MHz (periode 40 ns)

  dut: entity work.timer_mmio
    port map (
      clk      => clk,
      rst      => rst,
      addr     => addr,
      re       => re,
      we       => we,
      wdata    => wdata,
      rdata    => rdata,
      cycles_o => cycles_o
    );

  stim: process
  begin
    wait for 100 ns;
    rst <= '0';
    re  <= '1';

    wait for 200 ns; -- sekitar 5 siklus clock
    assert unsigned(rdata) >= 4
      report "ERROR: timer tidak bertambah setelah reset dilepas"
      severity error;

    -- Reset counter menjadi 0 via write MMIO
    re    <= '0';
    we    <= '1';
    wdata <= (others => '0');
    wait for 40 ns;
    we    <= '0';
    re    <= '1';
    wait for 40 ns;

    assert unsigned(rdata) <= 2
      report "ERROR: timer gagal di-reset lewat write MMIO"
      severity error;

    report "TB_TIMER_MMIO_PASS: siklus terbaca = " & integer'image(to_integer(unsigned(rdata)));
    wait;
  end process;
end architecture;
