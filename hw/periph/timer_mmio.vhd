library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity timer_mmio is
  port (
    clk       : in  std_logic;
    rst       : in  std_logic;
    addr      : in  std_logic_vector(31 downto 0);
    re        : in  std_logic;
    we        : in  std_logic;
    wdata     : in  std_logic_vector(31 downto 0);
    rdata     : out std_logic_vector(31 downto 0);
    cycles_o  : out std_logic_vector(31 downto 0)
  );
end entity;

architecture rtl of timer_mmio is
  signal cnt_r : unsigned(31 downto 0) := (others => '0');
begin
  process(clk)
  begin
    if rising_edge(clk) then
      if rst = '1' then
        cnt_r <= (others => '0');
      elsif we = '1' and addr(7 downto 0) = x"20" then
        -- Tulis ke offset 0x20 (0x2000_0020) untuk mereset/mengisi nilai penghitung
        cnt_r <= unsigned(wdata);
      else
        cnt_r <= cnt_r + 1;
      end if;
    end if;
  end process;

  cycles_o <= std_logic_vector(cnt_r);

  process(all)
  begin
    rdata <= (others => '0');
    if re = '1' and addr(7 downto 0) = x"20" then
      rdata <= std_logic_vector(cnt_r);
    end if;
  end process;
end architecture;
