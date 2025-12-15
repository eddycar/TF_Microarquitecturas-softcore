library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

use work.des_pkg.all;

entity des_top is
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
end entity;

architecture des_top_arq of des_top is

    signal subkeys : subkey_array;
    signal sk_done : std_logic;

begin
    key_schedule_inst : entity work.key_schedule
        port map(
            clk => clk,
            rst => rst,
            start => enable,
            mode_i => enc_dec_mode,
            key_i => key_i,
            subkeys_o => subkeys,
            sk_done_o => sk_done
        );

    des_core_inst : entity work.des_core
        port map(
            clk => clk,
            rst => rst,
            start => enable,
            data_i => data_i,
            subkeys_i => subkeys,
            sk_done_i => sk_done,
            data_o => data_o,
            done_o => done_o
        );
end architecture;