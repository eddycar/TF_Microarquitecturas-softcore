library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

entity des_top_tb is
end;

architecture des_top_tb_arq of des_top_tb is

    signal clk : std_logic := '0';
    signal rst : std_logic := '0';
    signal enable : std_logic := '0'; 
    signal enc_dec_mode : std_logic := '0';
    signal data_i : std_logic_vector(63 downto 0) := "0000000100100011010001010110011110001001101010111100110111101111";
    signal key_i : std_logic_vector(63 downto 0) := "0000000100100011010001010110011110001001101010111100110111101111";
    signal data_o : std_logic_vector(63 downto 0);
    signal done_o : std_logic;

    component des_top is
        port (
            clk : in std_logic;
            rst : in std_logic;
            enable : in std_logic;
            enc_dec_mode : in std_logic;
            data_i : in std_logic_vector(63 downto 0);
            key_i : in std_logic_vector(63 downto 0);
            data_o : out std_logic_vector(63 downto 0);
            done_o : out std_logic
        );
    end component;
begin

    des_top_inst : des_top
    port map(
        clk => clk,
        rst => rst,
        enable => enable,
        enc_dec_mode => enc_dec_mode,
        data_i => data_i,
        key_i => key_i,
        data_o => data_o,
        done_o => done_o
    );

    clk <= not clk after 10 ns;

    enable <= '1' after 10 ns,
              '0' after 30 ns,
              '1' after 1500 ns,
              '0' after 1520 ns;
    
     data_i <= "0001000100100011010001010110011110001001101010111100110111101111" after 1400 ns;

end architecture;